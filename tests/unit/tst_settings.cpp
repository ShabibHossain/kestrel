#include "core/storage/Database.h"
#include "services/settings/SettingsService.h"

#include <QTemporaryDir>
#include <QSignalSpy>
#include <QTest>

using namespace Kestrel;

namespace {
QString schemaPath()
{
    return QStringLiteral(KESTREL_TEST_DATA_DIR "/schemas/settings.schema.json");
}
} // namespace

class TestSettings : public QObject
{
    Q_OBJECT

private slots:
    void defaultsMatchSchema();
    void rejectsUnknownAndMistypedValues();
    void rejectsOutOfRangeAndPatterns();
    void persistsValidValues();
    void emitsChangeSignal();
};

void TestSettings::defaultsMatchSchema()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    Database db;
    QString error;
    QVERIFY2(db.open(dir.filePath(QStringLiteral("test.db")), &error), qPrintable(error));
    QVERIFY2(db.migrate(&error), qPrintable(error));

    SettingsService settings;
    QVERIFY2(settings.initialize(&db, schemaPath(), &error), qPrintable(error));

    QCOMPARE(settings.value(QStringLiteral("theme")).toString(),
             QStringLiteral("aurora-light"));
    QCOMPARE(settings.value(QStringLiteral("layout")).toString(),
             QStringLiteral("standard"));
    QCOMPARE(settings.value(QStringLiteral("searchProvider")).toString(),
             QStringLiteral("duckduckgo"));
    QCOMPARE(settings.value(QStringLiteral("animationsEnabled")).toBool(), true);
    QCOMPARE(settings.value(QStringLiteral("reduceMotion")).toBool(), false);
    QCOMPARE(settings.value(QStringLiteral("animateTabs")).toBool(), true);
    QCOMPARE(settings.value(QStringLiteral("animatePanels")).toBool(), true);
    QCOMPARE(settings.value(QStringLiteral("animateMenus")).toBool(), true);
    QCOMPARE(settings.value(QStringLiteral("animateHover")).toBool(), true);
    QCOMPARE(settings.value(QStringLiteral("restoreSession")).toBool(), true);
    QVERIFY(settings.contains(QStringLiteral("homepage")));
    QVERIFY(!settings.contains(QStringLiteral("nonexistent")));
    QCOMPARE(settings.schemaKeys().size(), 15);
}

void TestSettings::rejectsUnknownAndMistypedValues()
{
    QTemporaryDir dir;
    Database db;
    QString error;
    QVERIFY(db.open(dir.filePath(QStringLiteral("test.db")), &error));
    QVERIFY(db.migrate(&error));

    SettingsService settings;
    QVERIFY(settings.initialize(&db, schemaPath(), &error));

    QVERIFY(!settings.setValue(QStringLiteral("nonexistent"), 1, &error));
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(!settings.setValue(QStringLiteral("theme"), 42, &error));
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(!settings.setValue(QStringLiteral("animationsEnabled"),
                               QStringLiteral("yes"), &error));
    QVERIFY(!error.isEmpty());

    // Failed writes must not mutate the in-memory value.
    QCOMPARE(settings.value(QStringLiteral("theme")).toString(),
             QStringLiteral("aurora-light"));
}

void TestSettings::rejectsOutOfRangeAndPatterns()
{
    QTemporaryDir dir;
    Database db;
    QString error;
    QVERIFY(db.open(dir.filePath(QStringLiteral("test.db")), &error));
    QVERIFY(db.migrate(&error));

    SettingsService settings;
    QVERIFY(settings.initialize(&db, schemaPath(), &error));

    QVERIFY(!settings.setValue(QStringLiteral("animationSpeed"), 9.0, &error));
    QVERIFY(!settings.setValue(QStringLiteral("accentColor"),
                               QStringLiteral("red"), &error));
    QVERIFY(!settings.setValue(QStringLiteral("accentColor"),
                               QStringLiteral("#12345"), &error));
    QVERIFY2(settings.setValue(QStringLiteral("accentColor"),
                               QStringLiteral("#3E7A5B"), &error), qPrintable(error));
}

void TestSettings::persistsValidValues()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("test.db"));

    Database db;
    QString error;
    QVERIFY(db.open(path, &error));
    QVERIFY(db.migrate(&error));

    {
        SettingsService settings;
        QVERIFY(settings.initialize(&db, schemaPath(), &error));
        QVERIFY2(settings.setValue(QStringLiteral("theme"),
                                   QStringLiteral("midnight"), &error), qPrintable(error));
        QVERIFY(settings.setValue(QStringLiteral("animationSpeed"), 1.25, &error));
        QVERIFY(settings.setValue(QStringLiteral("reduceMotion"), true, &error));
    }

    // A second service on the same database must read back the stored values.
    SettingsService reloaded;
    QVERIFY2(reloaded.initialize(&db, schemaPath(), &error), qPrintable(error));
    QCOMPARE(reloaded.value(QStringLiteral("theme")).toString(),
             QStringLiteral("midnight"));
    QCOMPARE(reloaded.value(QStringLiteral("animationSpeed")).toDouble(), 1.25);
    QCOMPARE(reloaded.value(QStringLiteral("reduceMotion")).toBool(), true);
}

void TestSettings::emitsChangeSignal()
{
    QTemporaryDir dir;
    Database db;
    QString error;
    QVERIFY(db.open(dir.filePath(QStringLiteral("test.db")), &error));
    QVERIFY(db.migrate(&error));

    SettingsService settings;
    QVERIFY(settings.initialize(&db, schemaPath(), &error));

    QSignalSpy changed(&settings, &SettingsService::changed);
    QVERIFY2(settings.setValue(QStringLiteral("homepage"),
                               QStringLiteral("https://example.com"), &error), qPrintable(error));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(changed.first().at(0).toString(), QStringLiteral("homepage"));
    QCOMPARE(changed.first().at(1).toString(), QStringLiteral("https://example.com"));

    // Writing the same value again is a no-op and must not notify listeners.
    QVERIFY2(settings.setValue(QStringLiteral("homepage"),
                               QStringLiteral("https://example.com"), &error), qPrintable(error));
    QCOMPARE(changed.count(), 1);
}

QTEST_MAIN(TestSettings)
#include "tst_settings.moc"
