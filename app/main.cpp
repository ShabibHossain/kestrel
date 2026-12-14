#include "app/Application.h"
#include "core/tabs/BrowserTab.h"
#include "core/tabs/TabManager.h"
#include "customization/animations/MotionManager.h"
#include "customization/components/ComponentRegistry.h"
#include "customization/layouts/LayoutManager.h"
#include "customization/themes/ThemeManager.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickStyle>
#include <QtWebEngineQuick>

#include <cstdio>

namespace {

void registerQmlTypes()
{
    qmlRegisterUncreatableType<Kestrel::BrowserTab>(
        "Kestrel", 1, 0, "BrowserTab",
        QStringLiteral("Browser tabs are created by the tab manager"));
    qmlRegisterUncreatableType<Kestrel::TabManager>(
        "Kestrel", 1, 0, "TabManager",
        QStringLiteral("The tab manager is provided by the application"));
    qmlRegisterUncreatableType<Kestrel::ThemeManager>(
        "Kestrel", 1, 0, "ThemeManager",
        QStringLiteral("The theme manager is provided by the application"));
    qmlRegisterUncreatableType<Kestrel::LayoutManager>(
        "Kestrel", 1, 0, "LayoutManager",
        QStringLiteral("The layout manager is provided by the application"));
    qmlRegisterUncreatableType<Kestrel::MotionManager>(
        "Kestrel", 1, 0, "MotionManager",
        QStringLiteral("The motion manager is provided by the application"));
    qmlRegisterUncreatableType<Kestrel::ComponentRegistry>(
        "Kestrel", 1, 0, "ComponentRegistry",
        QStringLiteral("The component registry is provided by the application"));
}

void loadFonts()
{
    const QStringList fonts = {
        QStringLiteral(":/fonts/Inter-Regular.ttf"),
        QStringLiteral(":/fonts/Inter-Medium.ttf"),
        QStringLiteral(":/fonts/Inter-SemiBold.ttf"),
        QStringLiteral(":/fonts/Inter-Bold.ttf"),
    };
    for (const QString &font : fonts) {
        if (QFontDatabase::addApplicationFont(font) < 0) {
            std::fprintf(stderr, "Kestrel: could not load font %s\n",
                         font.toLocal8Bit().constData());
        }
    }
}

void reportFatal(const QString &message)
{
    std::fprintf(stderr, "Kestrel: %s\n", message.toLocal8Bit().constData());
    std::fflush(stderr);
}

void reportQmlWarnings(const QList<QQmlError> &warnings)
{
    for (const QQmlError &warning : warnings) {
        std::fprintf(stderr, "Kestrel QML: %s\n",
                     warning.toString().toLocal8Bit().constData());
    }
    std::fflush(stderr);
}

void connectQmlDiagnostics(QQmlApplicationEngine *engine)
{
    QObject::connect(engine, &QQmlEngine::warnings,
                     [](const QList<QQmlError> &warnings) {
                         reportQmlWarnings(warnings);
                     });
}

} // namespace

int main(int argc, char *argv[])
{
    QString dataRootOverride;
    for (int i = 1; i < argc; ++i) {
        const QString argument = QString::fromLocal8Bit(argv[i]);
        if (argument == QStringLiteral("--version") || argument == QStringLiteral("-v")) {
            std::printf("Kestrel 0.1.0\n");
            return 0;
        }
        if (argument == QStringLiteral("--help") || argument == QStringLiteral("-h")) {
            std::printf("Usage: kestrel [--data-root <directory>]\n"
                        "\n"
                        "  --data-root <directory>  Store profiles and settings in <directory>\n"
                        "  --version                Print the version and exit\n");
            return 0;
        }
        if (argument == QStringLiteral("--data-root")) {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "Kestrel: --data-root requires a directory\n");
                return 2;
            }
            dataRootOverride = QString::fromLocal8Bit(argv[++i]);
        }
    }

    // Qt WebEngine requires initialization before the application object.
    QtWebEngineQuick::initialize();

    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Kestrel"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("kestrel.browser"));
    QCoreApplication::setApplicationName(QStringLiteral("Kestrel"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    if (!dataRootOverride.isEmpty())
        qputenv("KESTREL_DATA_DIR", dataRootOverride.toLocal8Bit());

    QQuickStyle::setStyle(QStringLiteral("Basic"));
    registerQmlTypes();
    loadFonts();

    QQmlApplicationEngine engine;
    connectQmlDiagnostics(&engine);
    Kestrel::Application kestrel;

    QString startupError;
    if (!kestrel.initialize(&engine, &startupError)) {
        reportFatal(startupError);
        engine.rootContext()->setContextProperty(QStringLiteral("startupError"),
                                                 startupError);
        engine.rootContext()->setContextProperty(QStringLiteral("startupVersion"),
                                                 QCoreApplication::applicationVersion());
        engine.load(QUrl(QStringLiteral("qrc:/ui/qml/StartupError.qml")));
        if (engine.rootObjects().isEmpty())
            return 1;
        return app.exec();
    }

    QQmlContext *context = engine.rootContext();
    context->setContextProperty(QStringLiteral("Theme"), kestrel.themes());
    context->setContextProperty(QStringLiteral("Layout"), kestrel.layouts());
    context->setContextProperty(QStringLiteral("LayoutManager"), kestrel.layouts());
    context->setContextProperty(QStringLiteral("Motion"), kestrel.motion());
    context->setContextProperty(QStringLiteral("Components"), kestrel.components());
    context->setContextProperty(QStringLiteral("Engines"), kestrel.engines());
    context->setContextProperty(QStringLiteral("Profiles"), kestrel.profiles());
    context->setContextProperty(QStringLiteral("Settings"), kestrel.settings());
    context->setContextProperty(QStringLiteral("Search"), kestrel.search());
    context->setContextProperty(QStringLiteral("Tabs"), kestrel.tabs());
    context->setContextProperty(QStringLiteral("Bookmarks"), kestrel.bookmarks());
    context->setContextProperty(QStringLiteral("History"), kestrel.history());
    context->setContextProperty(QStringLiteral("Downloads"), kestrel.downloads());
    context->setContextProperty(QStringLiteral("Permissions"), kestrel.permissions());
    context->setContextProperty(QStringLiteral("Controller"), kestrel.controller());
    context->setContextProperty(QStringLiteral("StoragePath"), kestrel.dataDir());

    QObject::connect(&app, &QCoreApplication::aboutToQuit, [&kestrel]() {
        QString error;
        if (!kestrel.controller()->saveSession(&error) && !error.isEmpty())
            reportFatal(QStringLiteral("Could not save the session: %1").arg(error));
    });

    engine.load(QUrl(QStringLiteral("qrc:/ui/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        reportFatal(QStringLiteral("The browser interface failed to load"));
        return 1;
    }
    return app.exec();
}
