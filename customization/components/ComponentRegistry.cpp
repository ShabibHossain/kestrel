#include "customization/components/ComponentRegistry.h"

#include "customization/layouts/LayoutManager.h"

namespace Kestrel {

ComponentRegistry::ComponentRegistry(LayoutManager *layouts, QObject *parent)
    : QObject(parent)
    , m_layouts(layouts)
{
    m_builtins = {
        {QStringLiteral("tabStrip"),
         QStringLiteral("qrc:/ui/qml/shell/TabStrip.qml")},
        {QStringLiteral("toolbar"),
         QStringLiteral("qrc:/ui/qml/shell/Toolbar.qml")},
        {QStringLiteral("addressBar"),
         QStringLiteral("qrc:/ui/qml/shell/AddressBar.qml")},
        {QStringLiteral("startPage"),
         QStringLiteral("qrc:/ui/qml/pages/StartPage.qml")},
        {QStringLiteral("libraryPanel"),
         QStringLiteral("qrc:/ui/qml/panels/LibraryPanel.qml")},
        {QStringLiteral("appMenu"),
         QStringLiteral("qrc:/ui/qml/panels/AppMenu.qml")},
        {QStringLiteral("settingsDialog"),
         QStringLiteral("qrc:/ui/qml/dialogs/SettingsDialog.qml")},
        {QStringLiteral("permissionPrompt"),
         QStringLiteral("qrc:/ui/qml/dialogs/PermissionPrompt.qml")},
    };

    if (m_layouts) {
        connect(m_layouts, &LayoutManager::activeLayoutChanged,
                this, &ComponentRegistry::rebuild);
    }
    rebuild();
}

bool ComponentRegistry::isAllowedPath(const QString &path)
{
    if (path.contains(QStringLiteral("..")) || !path.endsWith(QStringLiteral(".qml")))
        return false;
    return path.startsWith(QStringLiteral("qrc:/ui/qml/"))
        || path.startsWith(QStringLiteral("qrc:/plugins/installed/"));
}

void ComponentRegistry::rebuild()
{
    m_paths = m_builtins;
    if (m_layouts) {
        const QVariantMap overrides = m_layouts->componentOverrides();
        for (auto it = overrides.begin(); it != overrides.end(); ++it) {
            const QString path = it.value().toString();
            if (!isAllowedPath(path)) {
                emit errorOccurred(QStringLiteral("Component override '%1' rejected")
                                       .arg(it.key()));
                continue;
            }
            m_paths.insert(it.key(), path);
        }
    }
    emit pathsChanged();
}

QString ComponentRegistry::url(const QString &id) const
{
    return m_paths.value(id).toString();
}

} // namespace Kestrel
