#pragma once

#include <QString>
#include <QUrl>

namespace Kestrel {

struct ResolvedNavigation {
    enum class Kind {
        Invalid,
        Search,
        Url,
        InternalNewTab,
    };

    Kind kind = Kind::Invalid;
    QUrl url;
    QString query;
    QString searchProviderId;
    QString error;

    bool isValid() const { return kind != Kind::Invalid; }
    bool isInternal() const { return kind == Kind::InternalNewTab; }
};

/**
 * Classifies address-bar input into a navigable URL or a search.
 *
 * Deliberately conservative: only http(s), file, and about:blank are accepted
 * as direct URL schemes from the address bar. javascript: and other script
 * schemes are rejected, not executed or searched. Bare hostnames become https,
 * except loopback/IPv4 hosts which use http.
 */
class AddressResolver
{
public:
    static ResolvedNavigation resolve(const QString &input,
                                      const QString &searchTemplate,
                                      const QString &providerId = {});
    static bool looksLikeUrl(const QString &input);
};

} // namespace Kestrel
