#include "core/navigation/AddressResolver.h"

#include <QTest>

using namespace Kestrel;

class TestAddressResolver : public QObject
{
    Q_OBJECT

private slots:
    void emptyIsInvalid();
    void fullHttpsUrlKeepsScheme();
    void bareDomainBecomesHttps();
    void loopbackUsesHttp();
    void ipv4UsesHttp();
    void hostWithPortAndPath();
    void multiWordBecomesSearch();
    void searchTemplateIsEncoded();
    void singleWordBecomesSearch();
    void rejectsScriptSchemes();
    void acceptsAboutBlank();
    void rejectsUnknownAboutAndKestrel();
    void internalNewTab();
};

void TestAddressResolver::emptyIsInvalid()
{
    QVERIFY(!AddressResolver::resolve(QString(), QString()).isValid());
    QVERIFY(!AddressResolver::resolve(QStringLiteral("   "), QString()).isValid());
}

void TestAddressResolver::fullHttpsUrlKeepsScheme()
{
    const ResolvedNavigation result =
        AddressResolver::resolve(QStringLiteral("https://example.com/path?q=1"),
                                 QString());
    QCOMPARE(result.kind, ResolvedNavigation::Kind::Url);
    QCOMPARE(result.url.toString(), QStringLiteral("https://example.com/path?q=1"));
}

void TestAddressResolver::bareDomainBecomesHttps()
{
    const ResolvedNavigation result =
        AddressResolver::resolve(QStringLiteral("example.com"), QString());
    QCOMPARE(result.kind, ResolvedNavigation::Kind::Url);
    QCOMPARE(result.url.scheme(), QStringLiteral("https"));
    QCOMPARE(result.url.host(), QStringLiteral("example.com"));
}

void TestAddressResolver::loopbackUsesHttp()
{
    const ResolvedNavigation result =
        AddressResolver::resolve(QStringLiteral("localhost"), QString());
    QCOMPARE(result.kind, ResolvedNavigation::Kind::Url);
    QCOMPARE(result.url.scheme(), QStringLiteral("http"));
    QCOMPARE(result.url.host(), QStringLiteral("localhost"));
}

void TestAddressResolver::ipv4UsesHttp()
{
    const ResolvedNavigation result =
        AddressResolver::resolve(QStringLiteral("127.0.0.1:8080"), QString());
    QCOMPARE(result.kind, ResolvedNavigation::Kind::Url);
    QCOMPARE(result.url.scheme(), QStringLiteral("http"));
    QCOMPARE(result.url.port(), 8080);
}

void TestAddressResolver::hostWithPortAndPath()
{
    const ResolvedNavigation result =
        AddressResolver::resolve(QStringLiteral("example.com:8443/status"), QString());
    QCOMPARE(result.kind, ResolvedNavigation::Kind::Url);
    QCOMPARE(result.url.scheme(), QStringLiteral("https"));
    QCOMPARE(result.url.port(), 8443);
    QCOMPARE(result.url.path(), QStringLiteral("/status"));
}

void TestAddressResolver::multiWordBecomesSearch()
{
    const ResolvedNavigation result = AddressResolver::resolve(
        QStringLiteral("qt webengine linux"),
        QStringLiteral("https://duckduckgo.com/?q={query}"),
        QStringLiteral("duckduckgo"));
    QCOMPARE(result.kind, ResolvedNavigation::Kind::Search);
    QCOMPARE(result.query, QStringLiteral("qt webengine linux"));
    QCOMPARE(result.searchProviderId, QStringLiteral("duckduckgo"));
}

void TestAddressResolver::searchTemplateIsEncoded()
{
    const ResolvedNavigation result = AddressResolver::resolve(
        QStringLiteral("c++ & qt"), QStringLiteral("https://example.org/?q={query}"));
    QCOMPARE(result.kind, ResolvedNavigation::Kind::Search);
    QVERIFY(result.url.toString().contains(QStringLiteral("c%2B%2B")));
    QVERIFY(result.url.toString().contains(QStringLiteral("%26")));
}

void TestAddressResolver::singleWordBecomesSearch()
{
    const ResolvedNavigation result =
        AddressResolver::resolve(QStringLiteral("kestrel"), QString());
    QCOMPARE(result.kind, ResolvedNavigation::Kind::Search);
    QVERIFY(result.url.isValid());
}

void TestAddressResolver::rejectsScriptSchemes()
{
    for (const QString &input : {QStringLiteral("javascript:alert(1)"),
                                 QStringLiteral("data:text/html,hi"),
                                 QStringLiteral("vbscript:msgbox")}) {
        const ResolvedNavigation result = AddressResolver::resolve(input, QString());
        QCOMPARE(result.kind, ResolvedNavigation::Kind::Invalid);
        QVERIFY(!result.error.isEmpty());
    }
}

void TestAddressResolver::acceptsAboutBlank()
{
    const ResolvedNavigation result =
        AddressResolver::resolve(QStringLiteral("about:blank"), QString());
    QCOMPARE(result.kind, ResolvedNavigation::Kind::Url);
    QCOMPARE(result.url.toString(), QStringLiteral("about:blank"));
}

void TestAddressResolver::rejectsUnknownAboutAndKestrel()
{
    QCOMPARE(AddressResolver::resolve(QStringLiteral("about:config"), QString()).kind,
             ResolvedNavigation::Kind::Invalid);
    QCOMPARE(AddressResolver::resolve(QStringLiteral("kestrel://settings"), QString()).kind,
             ResolvedNavigation::Kind::Invalid);
}

void TestAddressResolver::internalNewTab()
{
    for (const QString &input : {QStringLiteral("kestrel://newtab"),
                                 QStringLiteral("about:newtab")}) {
        const ResolvedNavigation result = AddressResolver::resolve(input, QString());
        QVERIFY(result.isInternal());
        QCOMPARE(result.kind, ResolvedNavigation::Kind::InternalNewTab);
    }
}

QTEST_MAIN(TestAddressResolver)
#include "tst_addressresolver.moc"
