#include "core/storage/Database.h"
#include "customization/animations/MotionManager.h"
#include "customization/layouts/LayoutManager.h"
#include "customization/themes/ThemeManager.h"
#include "services/settings/SettingsService.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QTest>

using namespace Kestrel;

namespace {
QString bundledThemes()
{
    return QStringLiteral(KESTREL_TEST_DATA_DIR "/defaults/themes");
}

QString bundledLayouts()
{
    return QStringLiteral(KESTREL_TEST_DATA_DIR "/defaults/layouts");
}

bool writeJson(const QString &path, const QJsonObject &object)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    file.write(QJsonDocument(object).toJson());
    return true;
}
} // namespace

class TestCustomization : public QObject
{
    Q_OBJECT

private slots:
    void loadsBundledThemes();
    void switchesThemeAndExposesValidColors();
    void accentOverrideRebuildsDerivedTokens();
    void rejectsUnknownTheme();
    void rejectsInvalidUserTheme();
    void loadsBundledLayouts();
    void switchesLayout();
    void rejectsLayoutWithDisallowedComponentPath();
    void rejectsUnknownLayout();
    void motionCategoriesSpeedAndReducedMotion();
};

void TestCustomization::loadsBundledThemes()
{
    QTemporaryDir userDir;
    ThemeManager themes(nullptr);
    QString error;
    QVERIFY2(themes.initialize(bundledThemes(), userDir.path(), &error),
             qPrintable(error));

    QCOMPARE(themes.activeThemeId(), QStringLiteral("aurora-light"));
    QCOMPARE(themes.availableThemes().size(), 4);
    QVERIFY(themes.issues().isEmpty());

    QStringList ids;
    for (const QVariant &entry : themes.availableThemes())
        ids.append(entry.toMap().value(QStringLiteral("id")).toString());
    ids.sort();
    QCOMPARE(ids, QStringList({QStringLiteral("aurora-light"), QStringLiteral("beige"),
                               QStringLiteral("midnight"), QStringLiteral("slate")}));
}

void TestCustomization::switchesThemeAndExposesValidColors()
{
    QTemporaryDir userDir;
    ThemeManager themes(nullptr);
    QString error;
    QVERIFY(themes.initialize(bundledThemes(), userDir.path(), &error));

    QVERIFY(themes.setTheme(QStringLiteral("midnight")));
    QCOMPARE(themes.activeThemeId(), QStringLiteral("midnight"));

    const QVariantMap tokens = themes.tokens();
    QCOMPARE(tokens.value(QStringLiteral("variant")).toString(), QStringLiteral("dark"));

    const QColor accent = tokens.value(QStringLiteral("accent")).value<QColor>();
    QVERIFY2(accent.isValid(), "accent token must be a color");
    QCOMPARE(accent.name(), QStringLiteral("#e58a5b"));

    // accentSoft is derived at runtime and must be a valid translucent color,
    // not the CSS rgba() string QML cannot parse.
    const QColor soft = tokens.value(QStringLiteral("accentSoft")).value<QColor>();
    QVERIFY2(soft.isValid(), "accentSoft token must be a color");
    QCOMPARE(soft.alpha(), 32);

    for (const QString &key : {QStringLiteral("bg"), QStringLiteral("surface"),
                               QStringLiteral("textPrimary"), QStringLiteral("border"),
                               QStringLiteral("onAccent"), QStringLiteral("focusRing")}) {
        QVERIFY2(tokens.value(key).value<QColor>().isValid(), qPrintable(key));
    }
}

void TestCustomization::accentOverrideRebuildsDerivedTokens()
{
    QTemporaryDir userDir;
    QTemporaryDir dataDir;
    Database db;
    QString error;
    QVERIFY(db.open(dataDir.filePath(QStringLiteral("kestrel.db")), &error));
    QVERIFY(db.migrate(&error));
    SettingsService settings;
    QVERIFY(settings.initialize(&db,
                                QStringLiteral(KESTREL_TEST_DATA_DIR
                                               "/schemas/settings.schema.json"),
                                &error));

    ThemeManager themes(&settings);
    QVERIFY(themes.initialize(bundledThemes(), userDir.path(), &error));

    QVERIFY2(themes.setAccentColor(QStringLiteral("#3E7A5B")), "setAccentColor failed");
    const QVariantMap tokens = themes.tokens();
    QCOMPARE(tokens.value(QStringLiteral("accent")).value<QColor>().name(),
             QStringLiteral("#3e7a5b"));

    const QColor soft = tokens.value(QStringLiteral("accentSoft")).value<QColor>();
    QVERIFY(soft.isValid());
    QCOMPARE(soft.alpha(), 32);
    QCOMPARE(soft.red(), 62);
    QCOMPARE(soft.green(), 122);
    QCOMPARE(soft.blue(), 91);

    // Invalid overrides are ignored rather than poisoning the palette.
    QVERIFY(!themes.setAccentColor(QStringLiteral("not-a-color")));
    QCOMPARE(themes.tokens().value(QStringLiteral("accent")).value<QColor>().name(),
             QStringLiteral("#3e7a5b"));
}

void TestCustomization::rejectsUnknownTheme()
{
    QTemporaryDir userDir;
    ThemeManager themes(nullptr);
    QString error;
    QVERIFY(themes.initialize(bundledThemes(), userDir.path(), &error));

    const QString before = themes.activeThemeId();
    QVERIFY(!themes.setTheme(QStringLiteral("does-not-exist")));
    QCOMPARE(themes.activeThemeId(), before);
}

void TestCustomization::rejectsInvalidUserTheme()
{
    QTemporaryDir userDir;
    QVERIFY(QDir().mkpath(userDir.path()));
    const QString path = userDir.filePath(QStringLiteral("broken.json"));
    QVERIFY(writeJson(path, QJsonObject{
        {QStringLiteral("schemaVersion"), 1},
        {QStringLiteral("id"), QStringLiteral("broken")},
        {QStringLiteral("name"), QStringLiteral("Broken")},
        {QStringLiteral("variant"), QStringLiteral("light")},
        {QStringLiteral("tokens"), QJsonObject{{QStringLiteral("bg"), QStringLiteral("#ffffff")}}},
    }));

    ThemeManager themes(nullptr);
    QString error;
    QVERIFY(themes.initialize(bundledThemes(), userDir.path(), &error));
    QVERIFY(!themes.issues().isEmpty());
    QVERIFY(themes.themeById(QStringLiteral("broken")).isEmpty());
    QCOMPARE(themes.availableThemes().size(), 4);
}

void TestCustomization::loadsBundledLayouts()
{
    QTemporaryDir userDir;
    LayoutManager layouts(nullptr);
    QString error;
    QVERIFY2(layouts.initialize(bundledLayouts(), userDir.path(), &error),
             qPrintable(error));

    QCOMPARE(layouts.activeLayoutId(), QStringLiteral("classic"));
    QCOMPARE(layouts.availableLayouts().size(), 4);
    QVERIFY(layouts.issues().isEmpty());
    QCOMPARE(layouts.active().value(QStringLiteral("regions"))
                 .toMap()
                 .value(QStringLiteral("tabStrip"))
                 .toMap()
                 .value(QStringLiteral("position"))
                 .toString(),
             QStringLiteral("top"));
    QCOMPARE(layouts.layoutById(QStringLiteral("standard"))
                 .value(QStringLiteral("components"))
                 .toMap()
                 .value(QStringLiteral("tabStrip"))
                 .toString(),
             QStringLiteral("qrc:/ui/qml/shell/TabStrip.qml"));
}

void TestCustomization::switchesLayout()
{
    QTemporaryDir userDir;
    LayoutManager layouts(nullptr);
    QString error;
    QVERIFY(layouts.initialize(bundledLayouts(), userDir.path(), &error));

    QVERIFY(layouts.setLayout(QStringLiteral("vertical")));
    QCOMPARE(layouts.activeLayoutId(), QStringLiteral("vertical"));
    QCOMPARE(layouts.layoutById(QStringLiteral("vertical"))
                 .value(QStringLiteral("regions"))
                 .toMap()
                 .value(QStringLiteral("tabStrip"))
                 .toMap()
                 .value(QStringLiteral("position"))
                 .toString(),
             QStringLiteral("left"));
}

void TestCustomization::rejectsLayoutWithDisallowedComponentPath()
{
    QTemporaryDir userDir;
    QVERIFY(QDir().mkpath(userDir.path()));
    const QString path = userDir.filePath(QStringLiteral("evil.json"));
    QVERIFY(writeJson(path, QJsonObject{
        {QStringLiteral("schemaVersion"), 1},
        {QStringLiteral("id"), QStringLiteral("evil")},
        {QStringLiteral("name"), QStringLiteral("Evil")},
        {QStringLiteral("regions"),
         QJsonObject{
             {QStringLiteral("tabStrip"),
              QJsonObject{{QStringLiteral("position"), QStringLiteral("top")}}},
             {QStringLiteral("toolbar"), QJsonObject{}},
         }},
        {QStringLiteral("components"),
         QJsonObject{{QStringLiteral("tabStrip"),
                      QStringLiteral("file:///tmp/evil.qml")}}},
    }));

    LayoutManager layouts(nullptr);
    QString error;
    QVERIFY(layouts.initialize(bundledLayouts(), userDir.path(), &error));
    QVERIFY(!layouts.issues().isEmpty());
    QVERIFY(layouts.layoutById(QStringLiteral("evil")).isEmpty());
    QCOMPARE(layouts.availableLayouts().size(), 4);
}

void TestCustomization::rejectsUnknownLayout()
{
    QTemporaryDir userDir;
    LayoutManager layouts(nullptr);
    QString error;
    QVERIFY(layouts.initialize(bundledLayouts(), userDir.path(), &error));

    QSignalSpy errors(&layouts, &LayoutManager::errorOccurred);
    QVERIFY(!layouts.setLayout(QStringLiteral("missing")));
    QCOMPARE(errors.count(), 1);
    QCOMPARE(layouts.activeLayoutId(), QStringLiteral("classic"));
}

void TestCustomization::motionCategoriesSpeedAndReducedMotion()
{
    QTemporaryDir userDir;
    QTemporaryDir dataDir;
    Database db;
    QString error;
    QVERIFY(db.open(dataDir.filePath(QStringLiteral("kestrel.db")), &error));
    QVERIFY(db.migrate(&error));

    SettingsService settings;
    QVERIFY(settings.initialize(&db,
                                QStringLiteral(KESTREL_TEST_DATA_DIR
                                               "/schemas/settings.schema.json"),
                                &error));

    ThemeManager themes(&settings);
    QVERIFY(themes.initialize(bundledThemes(), userDir.path(), &error));

    MotionManager motion(&settings);
    QVERIFY(motion.initialize(&themes, &error));
    QVERIFY(motion.runAnimations());
    QVERIFY(motion.durations().value(QStringLiteral("tab")).toInt() > 0);
    QVERIFY(motion.durations().value(QStringLiteral("panel")).toInt() > 0);
    QVERIFY(motion.durations().value(QStringLiteral("menu")).toInt() > 0);
    QVERIFY(motion.durations().value(QStringLiteral("hover")).toInt() > 0);
    QVERIFY(!motion.curves().value(QStringLiteral("emphasized")).toList().isEmpty());
    QVERIFY(!motion.springs().value(QStringLiteral("tabs")).toMap().isEmpty());

    // Categories are independent: turning tabs off leaves panels animating.
    QVERIFY(settings.setValue(QStringLiteral("animateTabs"), false, &error));
    QCOMPARE(motion.durations().value(QStringLiteral("tab")).toInt(), 0);
    QVERIFY(motion.durations().value(QStringLiteral("panel")).toInt() > 0);
    QVERIFY(!motion.tabAnimations());
    QVERIFY(motion.panelAnimations());

    QVERIFY(settings.setValue(QStringLiteral("animateTabs"), true, &error));
    QVERIFY(settings.setValue(QStringLiteral("animationSpeed"), 2.0, &error));
    // Aurora's slow duration is 300 ms; 2x speed halves it.
    QCOMPARE(motion.durations().value(QStringLiteral("panel")).toInt(), 150);

    QVERIFY(settings.setValue(QStringLiteral("reduceMotion"), true, &error));
    QCOMPARE(motion.durations().value(QStringLiteral("panel")).toInt(), 0);
    QCOMPARE(motion.durations().value(QStringLiteral("menu")).toInt(), 0);
    QVERIFY(!motion.runAnimations());

    QVERIFY(settings.setValue(QStringLiteral("reduceMotion"), false, &error));
    QVERIFY(settings.setValue(QStringLiteral("animationsEnabled"), false, &error));
    QCOMPARE(motion.durations().value(QStringLiteral("fast")).toInt(), 0);
    QVERIFY(!motion.enabled());
    QVERIFY(!motion.runAnimations());

    QVERIFY(settings.setValue(QStringLiteral("animationsEnabled"), true, &error));
    QVERIFY(motion.runAnimations());
    QVERIFY(motion.durations().value(QStringLiteral("fast")).toInt() > 0);
}

QTEST_MAIN(TestCustomization)
#include "tst_customization.moc"
