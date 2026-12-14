#pragma once

#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

namespace Kestrel {

class SettingsService;

/**
 * Validated region manifests.
 *
 * Layouts may move/hide supported regions and override component ids, but they
 * cannot reference arbitrary files or remote QML. Component overrides are
 * restricted to the shell's qrc UI prefix; plugins will get a package-scoped
 * prefix once installation and permissions exist.
 */
class LayoutManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString activeLayoutId READ activeLayoutId NOTIFY activeLayoutChanged)
    Q_PROPERTY(QVariantMap active READ active NOTIFY activeLayoutChanged)
    Q_PROPERTY(QVariantList availableLayouts READ availableLayouts NOTIFY availableLayoutsChanged)
    Q_PROPERTY(QVariantMap componentOverrides READ componentOverrides NOTIFY activeLayoutChanged)
    Q_PROPERTY(QStringList issues READ issues NOTIFY issuesChanged)

public:
    explicit LayoutManager(SettingsService *settings, QObject *parent = nullptr);

    bool initialize(const QString &bundledDir, const QString &userDir,
                    QString *errorMessage = nullptr);

    QString activeLayoutId() const { return m_activeId; }
    QVariantMap active() const { return m_active; }
    QVariantList availableLayouts() const;
    QVariantMap componentOverrides() const;
    QStringList issues() const { return m_issues; }

    Q_INVOKABLE bool setLayout(const QString &id);
    Q_INVOKABLE QVariantMap layoutById(const QString &id) const;

signals:
    void activeLayoutChanged();
    void availableLayoutsChanged();
    void issuesChanged();
    void errorOccurred(const QString &message);

private:
    void loadDirectory(const QString &directory, bool userLayouts);
    bool loadFile(const QString &filePath, bool userLayouts);
    bool validateLayout(const QVariantMap &layout, QString *errorMessage) const;
    void applyLayout(const QString &id);
    void addIssue(const QString &issue);
    static bool isAllowedComponentPath(const QString &path);

    SettingsService *m_settings = nullptr;
    QHash<QString, QVariantMap> m_layouts;
    QStringList m_order;
    QString m_activeId;
    QVariantMap m_active;
    QStringList m_issues;
};

} // namespace Kestrel
