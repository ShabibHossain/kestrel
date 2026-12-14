#include "core/storage/Database.h"
#include "services/search/SearchService.h"
#include "services/settings/SettingsService.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Kestrel;

namespace {
QString bundledProviders()
{
    return QStringLiteral(KESTREL_TEST_DATA_DIR "/defaults/search-providers.json");
}

QString schemaPath()
{
    return QStringLiteral(KESTREL_TEST_DATA_DIR "/schemas/settings.schema.json");
}

QVariantMap providerById(const SearchService &search, const QString &id)
{
    for (const QVariant &entry : search.providers()) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("id")).toString() == id)
            return map;
    }
    return {};
}
} // namespace

class TestSearch : public QObject
{
    Q_OBJECT

private slots:
    void loadsBundledProviders();
    void selectsProviderAndResolves();
    void addsCustomProviderAndReloads();
    void rejectsInvalidCustomProviders();
    void removesCustomProviderAndFallsBack();
};

void TestSearch::loadsBundledProviders()
{
    QTemporaryDir dir;
    Database db;
    SettingsService settings;
    QString error;
    QVERIFY(db.open(dir.filePath(QStringLiteral("kestrel.db")), &error));
    QVERIFY(db.migrate(&error));
    QVERIFY(settings.initialize(&db, schemaPath(), &error));

    SearchService search(&settings);
    QVERIFY2(search.initialize(bundledProviders(),
                               dir.filePath(QStringLiteral("search-providers.json")),
                               &error),
             qPrintable(error));

    QCOMPARE(search.providers().size(), 5);
    QCOMPARE(search.activeProviderId(), QStringLiteral("duckduckgo"));
    QCOMPARE(search.activeProviderName(), QStringLiteral("DuckDuckGo"));
    QVERIFY(search.activeTemplate().contains(QStringLiteral("{query}")));
    QVERIFY(!providerById(search, QStringLiteral("google"))
                 .value(QStringLiteral("custom")).toBool());
    QVERIFY(!search.isCustomProvider(QStringLiteral("google")));
}

void TestSearch::selectsProviderAndResolves()
{
    QTemporaryDir dir;
    Database db;
    SettingsService settings;
    QString error;
    QVERIFY(db.open(dir.filePath(QStringLiteral("kestrel.db")), &error));
    QVERIFY(db.migrate(&error));
    QVERIFY(settings.initialize(&db, schemaPath(), &error));

    SearchService search(&settings);
    QVERIFY(search.initialize(bundledProviders(),
                              dir.filePath(QStringLiteral("search-providers.json")),
                              &error));

    QSignalSpy active(&search, &SearchService::activeProviderChanged);
    QVERIFY(search.setActiveProvider(QStringLiteral("google")));
    QCOMPARE(search.activeProviderId(), QStringLiteral("google"));
    QCOMPARE(search.activeProviderName(), QStringLiteral("Google"));
    QCOMPARE(settings.value(QStringLiteral("searchProvider")).toString(),
             QStringLiteral("google"));
    QCOMPARE(active.count(), 1);

    const ResolvedNavigation query = search.resolve(QStringLiteral("kestrel browser"));
    QCOMPARE(query.kind, ResolvedNavigation::Kind::Search);
    QCOMPARE(query.searchProviderId, QStringLiteral("google"));
    QCOMPARE(query.url.toEncoded(),
             QByteArray("https://www.google.com/search?q=kestrel%20browser"));

    const ResolvedNavigation address = search.resolve(QStringLiteral("example.com"));
    QCOMPARE(address.kind, ResolvedNavigation::Kind::Url);
    QCOMPARE(address.url.toString(), QStringLiteral("https://example.com"));
}

void TestSearch::addsCustomProviderAndReloads()
{
    QTemporaryDir dir;
    Database db;
    SettingsService settings;
    QString error;
    QVERIFY(db.open(dir.filePath(QStringLiteral("kestrel.db")), &error));
    QVERIFY(db.migrate(&error));
    QVERIFY(settings.initialize(&db, schemaPath(), &error));

    const QString userFile = dir.filePath(QStringLiteral("search-providers.json"));
    SearchService search(&settings);
    QVERIFY(search.initialize(bundledProviders(), userFile, &error));

    QSignalSpy changes(&search, &SearchService::providersChanged);
    QVERIFY(search.addProvider(QStringLiteral("Focus Search"),
                               QStringLiteral("https://focus.example/search?q={query}")));
    QCOMPARE(changes.count(), 1);
    QCOMPARE(search.providers().size(), 6);

    const QVariantMap custom = providerById(search, QStringLiteral("custom-focus-search"));
    QVERIFY(!custom.isEmpty());
    QVERIFY(custom.value(QStringLiteral("custom")).toBool());
    QVERIFY(search.isCustomProvider(QStringLiteral("custom-focus-search")));
    QVERIFY(QFile::exists(userFile));

    QVERIFY(search.setActiveProvider(QStringLiteral("custom-focus-search")));
    const ResolvedNavigation resolved = search.resolve(QStringLiteral("privacy"));
    QCOMPARE(resolved.kind, ResolvedNavigation::Kind::Search);
    QCOMPARE(resolved.url.toString(),
             QStringLiteral("https://focus.example/search?q=privacy"));

    // A fresh service reads the custom engine from the profile file.
    SearchService reloaded(&settings);
    QVERIFY2(reloaded.initialize(bundledProviders(), userFile, &error), qPrintable(error));
    QCOMPARE(reloaded.activeProviderId(), QStringLiteral("custom-focus-search"));
    QCOMPARE(providerById(reloaded, QStringLiteral("custom-focus-search"))
                 .value(QStringLiteral("name")).toString(),
             QStringLiteral("Focus Search"));
}

void TestSearch::rejectsInvalidCustomProviders()
{
    QTemporaryDir dir;
    Database db;
    SettingsService settings;
    QString error;
    QVERIFY(db.open(dir.filePath(QStringLiteral("kestrel.db")), &error));
    QVERIFY(db.migrate(&error));
    QVERIFY(settings.initialize(&db, schemaPath(), &error));

    SearchService search(&settings);
    QVERIFY(search.initialize(bundledProviders(),
                              dir.filePath(QStringLiteral("search-providers.json")),
                              &error));

    QSignalSpy errors(&search, &SearchService::errorOccurred);
    QVERIFY(!search.addProvider(QString(), QStringLiteral("https://x.example/?q={query}")));
    QVERIFY(!search.addProvider(QStringLiteral("No placeholder"),
                                QStringLiteral("https://x.example/search")));
    QVERIFY(!search.addProvider(QStringLiteral("Script"),
                                QStringLiteral("javascript:alert(1)?q={query}")));
    QVERIFY(!search.addProvider(QStringLiteral("Spaces"),
                                QStringLiteral("not a url {query}")));
    QVERIFY(!search.removeProvider(QStringLiteral("google")));
    QCOMPARE(errors.count(), 5);
    QCOMPARE(search.providers().size(), 5);
}

void TestSearch::removesCustomProviderAndFallsBack()
{
    QTemporaryDir dir;
    Database db;
    SettingsService settings;
    QString error;
    QVERIFY(db.open(dir.filePath(QStringLiteral("kestrel.db")), &error));
    QVERIFY(db.migrate(&error));
    QVERIFY(settings.initialize(&db, schemaPath(), &error));

    const QString userFile = dir.filePath(QStringLiteral("search-providers.json"));
    SearchService search(&settings);
    QVERIFY(search.initialize(bundledProviders(), userFile, &error));

    QVERIFY(search.addProvider(QStringLiteral("Temporary"),
                               QStringLiteral("https://temp.example/?q={query}")));
    QVERIFY(search.setActiveProvider(QStringLiteral("custom-temporary")));
    QCOMPARE(search.activeProviderId(), QStringLiteral("custom-temporary"));

    QVERIFY(search.removeProvider(QStringLiteral("custom-temporary")));
    QCOMPARE(search.providers().size(), 5);
    QCOMPARE(search.activeProviderId(), QStringLiteral("duckduckgo"));
    QCOMPARE(settings.value(QStringLiteral("searchProvider")).toString(),
             QStringLiteral("duckduckgo"));

    QFile file(userFile);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QVERIFY(doc.isObject());
    QCOMPARE(doc.object().value(QStringLiteral("providers")).toArray().size(), 0);
}

QTEST_MAIN(TestSearch)
#include "tst_search.moc"
