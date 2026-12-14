#include "core/tabs/BrowserTab.h"
#include "core/tabs/TabManager.h"
#include "engines/engine-manager/EngineManager.h"

#include "fake_engine.h"

#include <QSignalSpy>
#include <QTest>

using namespace Kestrel;

class TestTabs : public QObject
{
    Q_OBJECT

private slots:
    void engineCreatesPages();
    void createAndActivateTabs();
    void navigateUpdatesTabState();
    void reorderTabs();
    void closeTabSelectsNeighbour();
    void closingOnlyTabCreatesReplacement();
    void closeOthersAndToRight();
    void nextAndPreviousWrap();
    void sessionRoundTrip();
    void shutdownStopsReplacement();

private:
    static void prepare(EngineManager &engines, FakeEngine *&fake);
};

void TestTabs::prepare(EngineManager &engines, FakeEngine *&fake)
{
    auto engine = std::make_unique<FakeEngine>();
    fake = engine.get();
    engines.registerEngine(std::move(engine));
    QString error;
    QVERIFY2(engines.initializeActive({}, &error), qPrintable(error));
}

void TestTabs::engineCreatesPages()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);
    QCOMPARE(engines.activeEngineId(), QStringLiteral("fake"));

    std::unique_ptr<IBrowserPage> page(engines.createPage());
    QVERIFY(page);
    QCOMPARE(fake->createdPages, 1);

    // Pages belong to the caller until adopted by a tab.
}

void TestTabs::createAndActivateTabs()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);

    TabManager tabs(&engines, nullptr, nullptr);
    QCOMPARE(tabs.count(), 0);

    BrowserTab *first = tabs.newTab();
    QVERIFY(first);
    QCOMPARE(tabs.count(), 1);
    QCOMPARE(tabs.activeIndex(), 0);
    QCOMPARE(tabs.activeTab(), first);
    QVERIFY(first->isNewTab());

    BrowserTab *second = tabs.newTabWithUrl(QUrl(QStringLiteral("https://example.com")));
    QVERIFY(second);
    QCOMPARE(tabs.count(), 2);
    QCOMPARE(tabs.activeIndex(), 1);
    QVERIFY(!second->isNewTab());
    QCOMPARE(fake->createdPages, 2);

    tabs.activate(0);
    QCOMPARE(tabs.activeIndex(), 0);
    QCOMPARE(tabs.activeTab(), first);

    // Background tabs must not steal focus.
    BrowserTab *third = tabs.createTab(QUrl(QStringLiteral("https://qt.io")), true);
    QVERIFY(third);
    QCOMPARE(tabs.count(), 3);
    QCOMPARE(tabs.activeIndex(), 0);
}

void TestTabs::navigateUpdatesTabState()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);

    TabManager tabs(&engines, nullptr, nullptr);
    BrowserTab *tab = tabs.newTab();
    QVERIFY(tab);

    QSignalSpy urlSpy(tab, &BrowserTab::urlChanged);
    tab->navigate(QUrl(QStringLiteral("https://example.com/docs")));
    QCOMPARE(urlSpy.count(), 1);
    QCOMPARE(tab->url(), QUrl(QStringLiteral("https://example.com/docs")));
    QCOMPARE(tab->title(), QStringLiteral("example.com"));
    QVERIFY(!tab->isNewTab());
    QVERIFY(tab->enginePage());
}

void TestTabs::reorderTabs()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);

    TabManager tabs(&engines, nullptr, nullptr);
    BrowserTab *a = tabs.newTab();
    BrowserTab *b = tabs.createTab(QUrl(QStringLiteral("https://a.example")), true);
    BrowserTab *c = tabs.createTab(QUrl(QStringLiteral("https://b.example")), true);
    QCOMPARE(tabs.activeIndex(), 0);

    const QString idA = a->id();
    tabs.moveTab(0, 2);
    QCOMPARE(tabs.get(2)->id(), idA);
    QCOMPARE(tabs.activeIndex(), 2); // active tab follows its id

    QCOMPARE(tabs.indexOfId(b->id()), 0);
    QCOMPARE(tabs.indexOfId(c->id()), 1);
}

void TestTabs::closeTabSelectsNeighbour()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);

    TabManager tabs(&engines, nullptr, nullptr);
    tabs.newTab();
    BrowserTab *second = tabs.createTab(QUrl(QStringLiteral("https://example.com")), true);
    tabs.activate(1);
    QCOMPARE(tabs.activeTab(), second);

    QSignalSpy closed(&tabs, &TabManager::tabClosed);
    tabs.closeActiveTab();
    QCOMPARE(tabs.count(), 1);
    QCOMPARE(closed.count(), 1);
    QCOMPARE(closed.first().at(0).toString(), second->id());
    QCOMPARE(tabs.activeIndex(), 0);
}

void TestTabs::closingOnlyTabCreatesReplacement()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);

    TabManager tabs(&engines, nullptr, nullptr);
    BrowserTab *only = tabs.newTab();
    const QString oldId = only->id();

    tabs.closeActiveTab();
    QCOMPARE(tabs.count(), 1);
    QVERIFY(tabs.activeTab());
    QVERIFY(tabs.activeTab()->id() != oldId);
    QVERIFY(tabs.activeTab()->isNewTab());
}

void TestTabs::closeOthersAndToRight()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);

    TabManager tabs(&engines, nullptr, nullptr);
    tabs.newTab();
    tabs.createTab(QUrl(QStringLiteral("https://one.example")), true);
    tabs.createTab(QUrl(QStringLiteral("https://two.example")), true);
    tabs.createTab(QUrl(QStringLiteral("https://three.example")), true);
    QCOMPARE(tabs.count(), 4);

    tabs.closeTabsToRight(1);
    QCOMPARE(tabs.count(), 2);

    tabs.closeOtherTabs(0);
    QCOMPARE(tabs.count(), 1);
    QCOMPARE(tabs.activeIndex(), 0);
}

void TestTabs::nextAndPreviousWrap()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);

    TabManager tabs(&engines, nullptr, nullptr);
    tabs.createTab(QUrl(QStringLiteral("https://one.example")), true);
    tabs.createTab(QUrl(QStringLiteral("https://two.example")), true);
    QCOMPARE(tabs.count(), 2);
    tabs.activate(0);

    tabs.nextTab();
    QCOMPARE(tabs.activeIndex(), 1);
    tabs.nextTab();
    QCOMPARE(tabs.activeIndex(), 0);
    tabs.previousTab();
    QCOMPARE(tabs.activeIndex(), 1);
}

void TestTabs::sessionRoundTrip()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);

    TabManager tabs(&engines, nullptr, nullptr);
    tabs.createTab(QUrl(QStringLiteral("https://one.example")), true);
    tabs.createTab(QUrl(QStringLiteral("https://two.example")), true);
    tabs.activate(1);

    const QVector<SessionTab> state = tabs.sessionTabs();
    QCOMPARE(state.size(), 2);
    QCOMPARE(state.at(0).url, QUrl(QStringLiteral("https://one.example")));
    QCOMPARE(state.at(1).url, QUrl(QStringLiteral("https://two.example")));
    QVERIFY(!state.at(0).active);
    QVERIFY(state.at(1).active);

    TabManager restored(&engines, nullptr, nullptr);
    restored.restoreSession(state);
    QCOMPARE(restored.count(), 2);
    QCOMPARE(restored.activeIndex(), 1);
    QCOMPARE(restored.activeTab()->url(), QUrl(QStringLiteral("https://two.example")));
}

void TestTabs::shutdownStopsReplacement()
{
    EngineManager engines;
    FakeEngine *fake = nullptr;
    prepare(engines, fake);

    TabManager tabs(&engines, nullptr, nullptr);
    tabs.newTab();
    tabs.shutdown();
    tabs.closeTab(0);
    QCOMPARE(tabs.count(), 0);
    QCOMPARE(tabs.activeIndex(), -1);
}

QTEST_GUILESS_MAIN(TestTabs)
#include "tst_tabs.moc"
