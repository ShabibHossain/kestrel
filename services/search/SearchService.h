#pragma once

#include "core/navigation/AddressResolver.h"

#include <QObject>
#include <QSet>
#include <QStringList>
#include <QVariantList>

namespace Kestrel {

class SettingsService;

/**
 * Loads search providers from validated JSON and resolves address-bar input.
 * Provider definitions are data, not code. Bundled providers are read-only;
 * a profile may add its own engines, stored in the profile directory.
 * No remote suggestion endpoint is contacted in 0.1.0.
 */
class SearchService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList providers READ providers NOTIFY providersChanged)
    Q_PROPERTY(QString activeProviderId READ activeProviderId NOTIFY activeProviderChanged)
    Q_PROPERTY(QString activeProviderName READ activeProviderName NOTIFY activeProviderChanged)

public:
    explicit SearchService(SettingsService *settings, QObject *parent = nullptr);

    bool initialize(const QString &bundledPath, const QString &userPath = QString(),
                    QString *errorMessage = nullptr);

    QVariantList providers() const { return m_providers; }
    QString activeProviderId() const;
    QString activeProviderName() const;
    QString activeTemplate() const;
    QString userProvidersPath() const { return m_userPath; }

    Q_INVOKABLE bool setActiveProvider(const QString &id);
    Q_INVOKABLE bool addProvider(const QString &name, const QString &url);
    Q_INVOKABLE bool removeProvider(const QString &id);
    Q_INVOKABLE bool isCustomProvider(const QString &id) const;
    ResolvedNavigation resolve(const QString &input) const;
    Q_INVOKABLE QString providerName(const QString &id) const;

signals:
    void providersChanged();
    void activeProviderChanged();
    void errorOccurred(const QString &message);

private:
    bool loadBundledProviders(const QString &path, QString *errorMessage);
    void loadUserProviders();
    void rebuildProviders();
    bool persistUserProviders(QString *errorMessage);
    QString templateFor(const QString &id) const;
    QString makeCustomProviderId(const QString &name) const;
    void refreshActive();

    SettingsService *m_settings = nullptr;
    QVariantList m_bundled;
    QVariantList m_custom;
    QSet<QString> m_customIds;
    QVariantList m_providers;
    QStringList m_ids;
    QString m_activeId;
    QString m_userPath;
};

} // namespace Kestrel
