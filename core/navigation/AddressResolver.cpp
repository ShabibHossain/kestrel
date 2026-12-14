#include "core/navigation/AddressResolver.h"

#include <QHostAddress>
#include <QRegularExpression>

namespace Kestrel {

namespace {
bool isAllowedScheme(const QString &scheme)
{
    const QString lower = scheme.toLower();
    return lower == QStringLiteral("http") || lower == QStringLiteral("https")
        || lower == QStringLiteral("file");
}

bool isLoopbackOrIp(const QString &host)
{
    if (host.compare(QStringLiteral("localhost"), Qt::CaseInsensitive) == 0)
        return true;
    QHostAddress address;
    return address.setAddress(host);
}

ResolvedNavigation searchUrl(const QString &query, const QString &searchTemplate,
                             const QString &providerId)
{
    ResolvedNavigation result;
    result.kind = ResolvedNavigation::Kind::Search;
    result.query = query;
    result.searchProviderId = providerId;
    QString templ = searchTemplate;
    if (templ.isEmpty())
        templ = QStringLiteral("https://duckduckgo.com/?q={query}");
    const QString encoded = QString::fromLatin1(QUrl::toPercentEncoding(query));
    templ.replace(QStringLiteral("{query}"), encoded);
    templ.replace(QStringLiteral("%s"), encoded);
    result.url = QUrl(templ, QUrl::TolerantMode);
    if (!result.url.isValid())
        result.kind = ResolvedNavigation::Kind::Invalid;
    return result;
}
} // namespace

ResolvedNavigation AddressResolver::resolve(const QString &input,
                                            const QString &searchTemplate,
                                            const QString &providerId)
{
    const QString text = input.trimmed();
    if (text.isEmpty())
        return {};

    if (text == QStringLiteral("kestrel://newtab")
        || text == QStringLiteral("about:newtab")) {
        ResolvedNavigation result;
        result.kind = ResolvedNavigation::Kind::InternalNewTab;
        result.url = QUrl(QStringLiteral("kestrel://newtab"));
        return result;
    }

    // Spaces are unambiguously a search query. This also prevents accidental
    // interpretation of a multi-word phrase as a host.
    if (text.contains(QRegularExpression(QStringLiteral("\\s"))))
        return searchUrl(text, searchTemplate, providerId);

    static const QRegularExpression schemePattern(
        QStringLiteral("^([A-Za-z][A-Za-z0-9+.-]*):"));
    static const QRegularExpression hostPortPattern(
        QStringLiteral("^[A-Za-z0-9._-]+:\\d+(?:[/?#].*)?$"));
    const QRegularExpressionMatch schemeMatch = schemePattern.match(text);
    // "example.com:8443/status" is a host and port, not the scheme
    // "example.com". Only treat the prefix as a scheme when it is not in this
    // unambiguous host:port shape.
    if (schemeMatch.hasMatch() && !hostPortPattern.match(text).hasMatch()) {
        const QString scheme = schemeMatch.captured(1).toLower();
        if (scheme == QStringLiteral("javascript") || scheme == QStringLiteral("data")
            || scheme == QStringLiteral("vbscript")) {
            ResolvedNavigation result;
            result.kind = ResolvedNavigation::Kind::Invalid;
            result.error = QStringLiteral("This address scheme is not allowed from the address bar");
            return result;
        }
        if (scheme == QStringLiteral("about")) {
            if (text.compare(QStringLiteral("about:blank"), Qt::CaseInsensitive) == 0) {
                ResolvedNavigation result;
                result.kind = ResolvedNavigation::Kind::Url;
                result.url = QUrl(QStringLiteral("about:blank"));
                return result;
            }
            ResolvedNavigation result;
            result.kind = ResolvedNavigation::Kind::Invalid;
            result.error = QStringLiteral("Unsupported about: address");
            return result;
        }
        if (scheme == QStringLiteral("kestrel")) {
            // Only the known internal surface is accepted; kestrel://anything
            // else is not a privileged escape hatch.
            ResolvedNavigation result;
            result.kind = ResolvedNavigation::Kind::Invalid;
            result.error = QStringLiteral("Unknown internal address");
            return result;
        }
        if (!isAllowedScheme(scheme)) {
            ResolvedNavigation result;
            result.kind = ResolvedNavigation::Kind::Invalid;
            result.error = QStringLiteral("Unsupported address scheme: %1").arg(scheme);
            return result;
        }

        QUrl url(text, QUrl::TolerantMode);
        if (scheme == QStringLiteral("http") || scheme == QStringLiteral("https")) {
            if (url.host().isEmpty()) {
                ResolvedNavigation result;
                result.kind = ResolvedNavigation::Kind::Invalid;
                result.error = QStringLiteral("The address is missing a host");
                return result;
            }
        }
        if (!url.isValid()) {
            ResolvedNavigation result;
            result.kind = ResolvedNavigation::Kind::Invalid;
            result.error = QStringLiteral("Invalid address");
            return result;
        }
        ResolvedNavigation result;
        result.kind = ResolvedNavigation::Kind::Url;
        result.url = url;
        return result;
    }

    // Bare host with port/path. Strip any userinfo; address bar input is never
    // allowed to smuggle credentials into a displayed URL.
    QString hostPart = text;
    const int slash = hostPart.indexOf(QLatin1Char('/'));
    if (slash >= 0)
        hostPart = hostPart.left(slash);
    const int colon = hostPart.lastIndexOf(QLatin1Char(':'));
    QString host = colon > 0 ? hostPart.left(colon) : hostPart;
    if (host.startsWith(QLatin1Char('[')) && host.endsWith(QLatin1Char(']')))
        host = host.mid(1, host.size() - 2);

    const bool loopback = isLoopbackOrIp(host);
    const bool hasDot = host.contains(QLatin1Char('.'));
    if (loopback || hasDot) {
        const QString scheme = loopback ? QStringLiteral("http") : QStringLiteral("https");
        QUrl url(QStringLiteral("%1://%2").arg(scheme, text), QUrl::TolerantMode);
        if (url.isValid() && !url.host().isEmpty()) {
            ResolvedNavigation result;
            result.kind = ResolvedNavigation::Kind::Url;
            result.url = url;
            return result;
        }
    }

    return searchUrl(text, searchTemplate, providerId);
}

bool AddressResolver::looksLikeUrl(const QString &input)
{
    return resolve(input, QString(), QString()).kind == ResolvedNavigation::Kind::Url;
}

} // namespace Kestrel
