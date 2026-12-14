#pragma once

#include <QObject>
#include <QVariantMap>

namespace Kestrel {

class LayoutManager;

/**
 * Stable component ids mapped to validated QML URLs.
 *
 * The shell loads these through Loader. Layouts can override an id only within
 * the allow-list enforced by LayoutManager and re-checked here. Plugin
 * component registration will extend this registry after package installation
 * and permission checks exist.
 */
class ComponentRegistry : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap paths READ paths NOTIFY pathsChanged)
    Q_PROPERTY(QStringList ids READ ids NOTIFY pathsChanged)

public:
    explicit ComponentRegistry(LayoutManager *layouts, QObject *parent = nullptr);

    QVariantMap paths() const { return m_paths; }
    QStringList ids() const { return m_builtins.keys(); }

    Q_INVOKABLE QString url(const QString &id) const;

signals:
    void pathsChanged();
    void errorOccurred(const QString &message);

private:
    void rebuild();
    static bool isAllowedPath(const QString &path);

    LayoutManager *m_layouts = nullptr;
    QVariantMap m_builtins;
    QVariantMap m_paths;
};

} // namespace Kestrel
