#include "services/search/SearchService.h"

#include "services/settings/SettingsService.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

namespace Kestrel {

namespace {
void setError(QString *out, const QString &message)
{
    if (out)
        *out = message;
}
} // namespace

SearchService::SearchService(SettingsService *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    if (m_settings) {
        connect(m_settings, &SettingsService::changed, this,
                [this](const QString &key, const QVariant &) {
                    if (key == QStringLiteral("searchProvider"))
                        refreshActive();
                });
    }
}

bool SearchService::initialize(const QString &providersPath, QString *errorMessage)
{
    QFile file(providersPath);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(errorMessage, QStringLiteral("Cannot read search providers %1: %2")
                                   .arg(providersPath, file.errorString()));
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        setError(errorMessage, QStringLiteral("Invalid search provider file %1: %2")
                                   .arg(providersPath, parseError.errorString()));
        return false;
    }

    const QJsonArray providers = doc.object().value(QStringLiteral("providers")).toArray();
    m_providers.clear();
    for (const QJsonValue &value : providers) {
        if (!value.isObject())
            continue;
        const QJsonObject obj = value.toObject();
        const QString id = obj.value(QStringLiteral("id")).toString();
        const QString name = obj.value(QStringLiteral("name")).toString();
        const QString url = obj.value(QStringLiteral("url")).toString();
        if (id.isEmpty() || name.isEmpty() || url.isEmpty())
            continue;
        if (!url.contains(QStringLiteral("{query}"))
            && !url.contains(QStringLiteral("%s"))) {
            continue;
        }
        QVariantMap provider;
        provider.insert(QStringLiteral("id"), id);
        provider.insert(QStringLiteral("name"), name);
        provider.insert(QStringLiteral("url"), url);
        provider.insert(QStringLiteral("description"),
                        obj.value(QStringLiteral("description")).toString());
        m_providers.append(provider);
    }

    if (m_providers.isEmpty()) {
        setError(errorMessage, QStringLiteral("No valid search providers found"));
        return false;
    }

    refreshActive();
    emit providersChanged();
    return true;
}

QString SearchService::activeProviderId() const
{
    return m_activeId;
}

QString SearchService::activeProviderName() const
{
    return providerName(m_activeId);
}

QString SearchService::templateFor(const QString &id) const
{
    for (const QVariant &entry : m_providers) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("id")).toString() == id)
            return map.value(QStringLiteral("url")).toString();
    }
    return {};
}

QString SearchService::providerName(const QString &id) const
{
    for (const QVariant &entry : m_providers) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("id")).toString() == id)
            return map.value(QStringLiteral("name")).toString();
    }
    return id;
}

QString SearchService::activeTemplate() const
{
    const QString templ = templateFor(m_activeId);
    if (!templ.isEmpty())
        return templ;
    if (!m_providers.isEmpty())
        return m_providers.first().toMap().value(QStringLiteral("url")).toString();
    return QStringLiteral("https://duckduckgo.com/?q={query}");
}

void SearchService::refreshActive()
{
    const QString previous = m_activeId;
    QString requested = m_settings
        ? m_settings->value(QStringLiteral("searchProvider")).toString()
        : QStringLiteral("duckduckgo");
    if (templateFor(requested).isEmpty()) {
        requested = m_providers.isEmpty()
            ? QStringLiteral("duckduckgo")
            : m_providers.first().toMap().value(QStringLiteral("id")).toString();
    }
    m_activeId = requested;
    if (previous != m_activeId)
        emit activeProviderChanged();
}

bool SearchService::setActiveProvider(const QString &id)
{
    if (templateFor(id).isEmpty()) {
        emit errorOccurred(QStringLiteral("Unknown search provider: %1").arg(id));
        return false;
    }
    if (!m_settings)
        return false;
    return m_settings->setValue(QStringLiteral("searchProvider"), id);
}

ResolvedNavigation SearchService::resolve(const QString &input) const
{
    return AddressResolver::resolve(input, activeTemplate(), m_activeId);
}

} // namespace Kestrel
