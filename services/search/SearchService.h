#pragma once

#include "core/navigation/AddressResolver.h"

#include <QObject>
#include <QVariantList>

namespace Kestrel {

class SettingsService;

/**
 * Loads search providers from validated JSON and resolves address-bar input.
 * Provider definitions are data, not code. No remote suggestion endpoint is
 * contacted in 0.1.0.
 */
class SearchService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList providers READ providers NOTIFY providersChanged)
    Q_PROPERTY(QString activeProviderId READ activeProviderId NOTIFY activeProviderChanged)
    Q_PROPERTY(QString activeProviderName READ activeProviderName NOTIFY activeProviderChanged)

public:
    explicit SearchService(SettingsService *settings, QObject *parent = nullptr);

    bool initialize(const QString &providersPath, QString *errorMessage = nullptr);

    QVariantList providers() const { return m_providers; }
    QString activeProviderId() const;
    QString activeProviderName() const;
    QString activeTemplate() const;

    Q_INVOKABLE bool setActiveProvider(const QString &id);
    ResolvedNavigation resolve(const QString &input) const;
    Q_INVOKABLE QString providerName(const QString &id) const;

signals:
    void providersChanged();
    void activeProviderChanged();
    void errorOccurred(const QString &message);

private:
    QString templateFor(const QString &id) const;
    void refreshActive();

    SettingsService *m_settings = nullptr;
    QVariantList m_providers;
    QString m_activeId;
};

} // namespace Kestrel
