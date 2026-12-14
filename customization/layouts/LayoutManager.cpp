#include "customization/layouts/LayoutManager.h"

#include "services/settings/SettingsService.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QSet>

namespace Kestrel {

namespace {
void setError(QString *out, const QString &message)
{
    if (out)
        *out = message;
}
} // namespace

LayoutManager::LayoutManager(SettingsService *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
}

bool LayoutManager::initialize(const QString &bundledDir, const QString &userDir,
                               QString *errorMessage)
{
    m_layouts.clear();
    m_order.clear();
    m_issues.clear();

    loadDirectory(bundledDir, false);
    if (!userDir.isEmpty()) {
        QDir().mkpath(userDir);
        loadDirectory(userDir, true);
    }

    if (m_layouts.isEmpty()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("No valid layouts found in %1").arg(bundledDir);
        return false;
    }

    if (m_settings) {
        connect(m_settings, &SettingsService::changed, this,
                [this](const QString &key, const QVariant &value) {
                    if (key == QStringLiteral("layout"))
                        applyLayout(value.toString());
                });
    }

    QString requested = m_settings
        ? m_settings->value(QStringLiteral("layout")).toString()
        : QString();
    if (!m_layouts.contains(requested))
        requested = m_order.first();

    applyLayout(requested);
    emit availableLayoutsChanged();
    emit issuesChanged();
    return true;
}

void LayoutManager::loadDirectory(const QString &directory, bool userLayouts)
{
    QDir dir(directory);
    if (!dir.exists()) {
        if (userLayouts)
            return;
        addIssue(QStringLiteral("Layout directory does not exist: %1").arg(directory));
        return;
    }
    const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files,
                                            QDir::Name);
    for (const QString &file : files)
        loadFile(dir.filePath(file), userLayouts);
}

bool LayoutManager::loadFile(const QString &filePath, bool userLayouts)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        addIssue(QStringLiteral("%1: %2").arg(filePath, file.errorString()));
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        addIssue(QStringLiteral("%1: %2").arg(filePath, parseError.errorString()));
        return false;
    }

    const QVariantMap layout = doc.object().toVariantMap();
    if (layout.value(QStringLiteral("schemaVersion")).toInt() != 1) {
        addIssue(QStringLiteral("%1: unsupported schemaVersion").arg(filePath));
        return false;
    }
    const QString id = layout.value(QStringLiteral("id")).toString();
    if (id.isEmpty() || layout.value(QStringLiteral("name")).toString().isEmpty()) {
        addIssue(QStringLiteral("%1: layout id and name are required").arg(filePath));
        return false;
    }
    QString validationError;
    if (!validateLayout(layout, &validationError)) {
        addIssue(QStringLiteral("%1 (%2): %3")
                     .arg(layout.value(QStringLiteral("name")).toString(), filePath,
                          validationError));
        return false;
    }

    if (m_layouts.contains(id)) {
        if (!userLayouts) {
            addIssue(QStringLiteral("%1: duplicate layout id '%2' ignored")
                         .arg(filePath, id));
            return false;
        }
    } else {
        m_order.append(id);
    }
    m_layouts.insert(id, layout);
    return true;
}

bool LayoutManager::isAllowedComponentPath(const QString &path)
{
    if (path.contains(QStringLiteral("..")))
        return false;
    if (path.startsWith(QStringLiteral("qrc:/ui/qml/")))
        return true;
    // Reserved for installed plugin packages. ComponentRegistry applies the
    // package-specific allow-list; layouts alone cannot authorize new origins.
    if (path.startsWith(QStringLiteral("qrc:/plugins/installed/")))
        return true;
    return false;
}

bool LayoutManager::validateLayout(const QVariantMap &layout,
                                   QString *errorMessage) const
{
    auto fail = [&](const QString &message) {
        setError(errorMessage, message);
        return false;
    };

    const QVariantMap regions = layout.value(QStringLiteral("regions")).toMap();
    if (regions.isEmpty())
        return fail(QStringLiteral("regions are required"));

    const QVariantMap tabStrip = regions.value(QStringLiteral("tabStrip")).toMap();
    if (tabStrip.isEmpty())
        return fail(QStringLiteral("regions.tabStrip is required"));
    const QString position = tabStrip.value(QStringLiteral("position")).toString();
    if (position != QStringLiteral("top") && position != QStringLiteral("left"))
        return fail(QStringLiteral("tabStrip.position must be 'top' or 'left'"));
    const double stripHeight = tabStrip.value(QStringLiteral("height"), 42).toDouble();
    if (stripHeight < 28 || stripHeight > 96)
        return fail(QStringLiteral("tabStrip.height must be 28..96"));
    const double stripWidth = tabStrip.value(QStringLiteral("width"), 232).toDouble();
    if (stripWidth < 160 || stripWidth > 420)
        return fail(QStringLiteral("tabStrip.width must be 160..420"));

    const QVariantMap toolbar = regions.value(QStringLiteral("toolbar")).toMap();
    if (toolbar.isEmpty())
        return fail(QStringLiteral("regions.toolbar is required"));
    const double toolbarHeight = toolbar.value(QStringLiteral("height"), 52).toDouble();
    if (toolbarHeight < 32 || toolbarHeight > 96)
        return fail(QStringLiteral("toolbar.height must be 32..96"));

    const QVariantMap library = regions.value(QStringLiteral("library")).toMap();
    const double libraryWidth = library.value(QStringLiteral("width"), 336).toDouble();
    if (libraryWidth < 240 || libraryWidth > 560)
        return fail(QStringLiteral("library.width must be 240..560"));

    const QVariantMap tabs = layout.value(QStringLiteral("tabs")).toMap();
    const QString style = tabs.value(QStringLiteral("style"), QStringLiteral("rounded"))
                              .toString();
    static const QSet<QString> styles = {QStringLiteral("rounded"),
                                         QStringLiteral("squared"),
                                         QStringLiteral("capsule"),
                                         QStringLiteral("floating")};
    if (!styles.contains(style))
        return fail(QStringLiteral("tabs.style is not supported"));
    const double minWidth = tabs.value(QStringLiteral("minWidth"), 120).toDouble();
    const double maxWidth = tabs.value(QStringLiteral("maxWidth"), 220).toDouble();
    if (minWidth < 80 || minWidth > 320 || maxWidth < minWidth || maxWidth > 480)
        return fail(QStringLiteral("tabs widths are out of range"));

    const QVariantMap addressBar = layout.value(QStringLiteral("addressBar")).toMap();
    const QString addressStyle = addressBar.value(QStringLiteral("style"),
                                                  QStringLiteral("pill")).toString();
    if (addressStyle != QStringLiteral("pill")
        && addressStyle != QStringLiteral("rounded")
        && addressStyle != QStringLiteral("squared")) {
        return fail(QStringLiteral("addressBar.style is not supported"));
    }

    const QVariantMap components = layout.value(QStringLiteral("components")).toMap();
    for (auto it = components.begin(); it != components.end(); ++it) {
        if (it.value().metaType().id() != QMetaType::QString)
            return fail(QStringLiteral("component override '%1' is not a string").arg(it.key()));
        if (!isAllowedComponentPath(it.value().toString()))
            return fail(QStringLiteral("component override '%1' uses a disallowed path").arg(it.key()));
    }

    return true;
}

void LayoutManager::applyLayout(const QString &id)
{
    auto it = m_layouts.find(id);
    if (it == m_layouts.end())
        return;

    m_activeId = id;
    m_active = it.value();

    if (m_settings) {
        const QString stored = m_settings->value(QStringLiteral("layout")).toString();
        if (stored != id)
            m_settings->setValue(QStringLiteral("layout"), id);
    }

    emit activeLayoutChanged();
}

bool LayoutManager::setLayout(const QString &id)
{
    if (!m_layouts.contains(id)) {
        emit errorOccurred(QStringLiteral("Unknown layout: %1").arg(id));
        return false;
    }
    if (m_settings)
        m_settings->setValue(QStringLiteral("layout"), id);
    applyLayout(id);
    return true;
}

QVariantList LayoutManager::availableLayouts() const
{
    QVariantList result;
    for (const QString &id : m_order) {
        auto it = m_layouts.constFind(id);
        if (it == m_layouts.constEnd())
            continue;
        const QVariantMap layout = it.value();
        result.append(QVariantMap{
            {QStringLiteral("id"), layout.value(QStringLiteral("id"))},
            {QStringLiteral("name"), layout.value(QStringLiteral("name"))},
            {QStringLiteral("description"), layout.value(QStringLiteral("description"))},
            {QStringLiteral("author"), layout.value(QStringLiteral("author"))},
            {QStringLiteral("tabPosition"),
             layout.value(QStringLiteral("regions"))
                 .toMap()
                 .value(QStringLiteral("tabStrip"))
                 .toMap()
                 .value(QStringLiteral("position"))},
        });
    }
    return result;
}

QVariantMap LayoutManager::componentOverrides() const
{
    return m_active.value(QStringLiteral("components")).toMap();
}

QVariantMap LayoutManager::layoutById(const QString &id) const
{
    return m_layouts.value(id);
}

void LayoutManager::addIssue(const QString &issue)
{
    m_issues.append(issue);
}

} // namespace Kestrel
