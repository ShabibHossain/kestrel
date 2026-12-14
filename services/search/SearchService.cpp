#include "services/search/SearchService.h"

#include "services/settings/SettingsService.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUrl>

namespace Kestrel {

namespace {
void setError(QString *out, const QString &message)
{
    if (out)
        *out = message;
}

QString providerIdFromName(const QString &name)
{
    QString slug = name.toLower();
    slug.replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")),
                 QStringLiteral("-"));
    slug.remove(QRegularExpression(QStringLiteral("^-+|-+$")));
    if (slug.size() > 32)
        slug.truncate(32);
    slug.remove(QRegularExpression(QStringLiteral("-+$")));
    return slug.isEmpty() ? QStringLiteral("engine") : slug;
}

bool validateProviderUrl(const QString &input, QString *errorMessage)
{
    const QString url = input.trimmed();
    if (url.isEmpty()) {
        setError(errorMessage, QStringLiteral("Enter a search URL"));
        return false;
    }
    if (url.contains(QRegularExpression(QStringLiteral("\\s")))) {
        setError(errorMessage, QStringLiteral("A search URL cannot contain spaces"));
        return false;
    }
    if (!url.contains(QStringLiteral("{query}")) && !url.contains(QStringLiteral("%s"))) {
        setError(errorMessage,
                 QStringLiteral("A search URL must contain {query} where the search text goes"));
        return false;
    }
    const QUrl parsed(url, QUrl::TolerantMode);
    const QString scheme = parsed.scheme().toLower();
    if (!parsed.isValid() || (scheme != QStringLiteral("https")
                              && scheme != QStringLiteral("http"))) {
        setError(errorMessage, QStringLiteral("A search URL must be a valid http(s) address"));
        return false;
    }
    if (parsed.host().isEmpty()) {
        setError(errorMessage, QStringLiteral("A search URL must include a host"));
        return false;
    }
    // A template is not navigable as-is, so QUrl's path checks are enough here.
    return true;
}

QVariantMap customProviderMap(const QJsonObject &object)
{
    QVariantMap provider;
    provider.insert(QStringLiteral("id"), object.value(QStringLiteral("id")).toString());
    provider.insert(QStringLiteral("name"), object.value(QStringLiteral("name")).toString());
    provider.insert(QStringLiteral("url"), object.value(QStringLiteral("url")).toString());
    const QString description = object.value(QStringLiteral("description")).toString();
    provider.insert(QStringLiteral("description"),
                    description.isEmpty() ? QStringLiteral("Custom search engine.")
                                          : description);
    provider.insert(QStringLiteral("custom"), true);
    return provider;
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

bool SearchService::initialize(const QString &bundledPath, const QString &userPath,
                               QString *errorMessage)
{
    m_bundled.clear();
    m_custom.clear();
    m_customIds.clear();
    m_ids.clear();
    m_userPath = userPath;

    if (!loadBundledProviders(bundledPath, errorMessage))
        return false;

    // A broken profile-level provider file must not stop the browser from
    // starting. Valid entries load, invalid ones are reported and skipped.
    if (!m_userPath.isEmpty())
        loadUserProviders();

    rebuildProviders();
    if (m_providers.isEmpty()) {
        setError(errorMessage, QStringLiteral("No valid search providers found"));
        return false;
    }

    refreshActive();
    emit providersChanged();
    return true;
}

bool SearchService::loadBundledProviders(const QString &path, QString *errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(errorMessage, QStringLiteral("Cannot read search providers %1: %2")
                                   .arg(path, file.errorString()));
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        setError(errorMessage, QStringLiteral("Invalid search provider file %1: %2")
                                   .arg(path, parseError.errorString()));
        return false;
    }

    const QJsonArray providers = doc.object().value(QStringLiteral("providers")).toArray();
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
        provider.insert(QStringLiteral("custom"), false);
        if (m_ids.contains(id))
            continue;
        m_bundled.append(provider);
        m_ids.append(id);
    }

    if (m_bundled.isEmpty()) {
        setError(errorMessage, QStringLiteral("No valid search providers found"));
        return false;
    }
    return true;
}

void SearchService::loadUserProviders()
{
    QFile file(m_userPath);
    if (!file.exists())
        return;
    if (!file.open(QIODevice::ReadOnly)) {
        emit errorOccurred(QStringLiteral("Cannot read custom search engines: %1")
                               .arg(file.errorString()));
        return;
    }
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        emit errorOccurred(QStringLiteral("Ignoring invalid custom search engine file: %1")
                               .arg(parseError.errorString()));
        return;
    }

    static const QRegularExpression idPattern(
        QStringLiteral("^[a-z0-9][a-z0-9-]{1,47}$"));
    const QJsonArray providers = doc.object().value(QStringLiteral("providers")).toArray();
    for (const QJsonValue &value : providers) {
        if (!value.isObject())
            continue;
        const QJsonObject object = value.toObject();
        const QString id = object.value(QStringLiteral("id")).toString();
        const QString name = object.value(QStringLiteral("name")).toString().trimmed();
        const QString url = object.value(QStringLiteral("url")).toString().trimmed();

        QString urlError;
        if (!idPattern.match(id).hasMatch() || name.isEmpty() || name.size() > 60
            || !validateProviderUrl(url, &urlError)) {
            emit errorOccurred(QStringLiteral("Ignoring invalid custom search engine '%1'")
                                   .arg(id.isEmpty() ? name : id));
            continue;
        }
        if (m_ids.contains(id)) {
            emit errorOccurred(QStringLiteral("Ignoring duplicate search engine id '%1'")
                                   .arg(id));
            continue;
        }
        QJsonObject normalized = object;
        normalized.insert(QStringLiteral("name"), name);
        normalized.insert(QStringLiteral("url"), url);
        m_custom.append(customProviderMap(normalized));
        m_customIds.insert(id);
        m_ids.append(id);
    }
}

void SearchService::rebuildProviders()
{
    m_providers = m_bundled;
    for (const QVariant &entry : m_custom)
        m_providers.append(entry);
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

QString SearchService::makeCustomProviderId(const QString &name) const
{
    const QString base = QStringLiteral("custom-") + providerIdFromName(name);
    QString candidate = base;
    int suffix = 2;
    while (m_ids.contains(candidate)) {
        candidate = base + QLatin1Char('-') + QString::number(suffix);
        ++suffix;
    }
    return candidate;
}

bool SearchService::addProvider(const QString &name, const QString &url)
{
    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty()) {
        emit errorOccurred(QStringLiteral("Enter a name for the search engine"));
        return false;
    }
    if (trimmedName.size() > 60) {
        emit errorOccurred(QStringLiteral("Search engine names are limited to 60 characters"));
        return false;
    }
    QString urlError;
    if (!validateProviderUrl(url, &urlError)) {
        emit errorOccurred(urlError);
        return false;
    }
    if (m_userPath.isEmpty()) {
        emit errorOccurred(QStringLiteral("This profile cannot store custom search engines"));
        return false;
    }

    const QString id = makeCustomProviderId(trimmedName);
    QVariantMap provider;
    provider.insert(QStringLiteral("id"), id);
    provider.insert(QStringLiteral("name"), trimmedName);
    provider.insert(QStringLiteral("url"), url.trimmed());
    provider.insert(QStringLiteral("description"), QStringLiteral("Custom search engine."));
    provider.insert(QStringLiteral("custom"), true);

    m_custom.append(provider);
    m_customIds.insert(id);
    m_ids.append(id);
    rebuildProviders();

    QString persistError;
    if (!persistUserProviders(&persistError)) {
        m_custom.removeLast();
        m_customIds.remove(id);
        m_ids.removeAll(id);
        rebuildProviders();
        emit errorOccurred(QStringLiteral("Could not save the search engine: %1")
                               .arg(persistError));
        return false;
    }

    emit providersChanged();
    return true;
}

bool SearchService::removeProvider(const QString &id)
{
    if (!m_customIds.contains(id)) {
        emit errorOccurred(QStringLiteral("Only custom search engines can be removed"));
        return false;
    }

    int index = -1;
    for (int i = 0; i < m_custom.size(); ++i) {
        if (m_custom.at(i).toMap().value(QStringLiteral("id")).toString() == id) {
            index = i;
            break;
        }
    }
    if (index < 0)
        return false;

    const QVariant removed = m_custom.takeAt(index);
    m_customIds.remove(id);
    m_ids.removeAll(id);
    rebuildProviders();

    QString persistError;
    if (!persistUserProviders(&persistError)) {
        m_custom.insert(index, removed);
        m_customIds.insert(id);
        m_ids.append(id);
        rebuildProviders();
        emit errorOccurred(QStringLiteral("Could not remove the search engine: %1")
                               .arg(persistError));
        return false;
    }

    if (m_activeId == id) {
        const QString fallback = m_providers.isEmpty()
            ? QStringLiteral("duckduckgo")
            : m_providers.first().toMap().value(QStringLiteral("id")).toString();
        m_activeId = fallback;
        if (m_settings)
            m_settings->setValue(QStringLiteral("searchProvider"), fallback);
        emit activeProviderChanged();
    }

    emit providersChanged();
    return true;
}

bool SearchService::isCustomProvider(const QString &id) const
{
    return m_customIds.contains(id);
}

bool SearchService::persistUserProviders(QString *errorMessage)
{
    if (m_userPath.isEmpty()) {
        setError(errorMessage, QStringLiteral("No profile search provider file is configured"));
        return false;
    }
    const QFileInfo info(m_userPath);
    if (!QDir().mkpath(info.absolutePath())) {
        setError(errorMessage, QStringLiteral("Cannot create the profile directory"));
        return false;
    }

    QJsonArray array;
    for (const QVariant &entry : m_custom) {
        const QVariantMap map = entry.toMap();
        array.append(QJsonObject{
            {QStringLiteral("id"), map.value(QStringLiteral("id")).toString()},
            {QStringLiteral("name"), map.value(QStringLiteral("name")).toString()},
            {QStringLiteral("url"), map.value(QStringLiteral("url")).toString()},
            {QStringLiteral("description"),
             map.value(QStringLiteral("description")).toString()},
        });
    }
    const QJsonObject root{
        {QStringLiteral("schemaVersion"), 1},
        {QStringLiteral("providers"), array},
    };

    QSaveFile file(m_userPath);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(errorMessage, file.errorString());
        return false;
    }
    if (file.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) < 0
        || !file.commit()) {
        setError(errorMessage, file.errorString());
        return false;
    }
    return true;
}

ResolvedNavigation SearchService::resolve(const QString &input) const
{
    return AddressResolver::resolve(input, activeTemplate(), m_activeId);
}

} // namespace Kestrel
