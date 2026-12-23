/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "matchstore.h"

#include <KConfigGroup>

#include <QFile>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

class MatchStoreTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        QList<StoredMatch> none;
        MatchStore::save(MatchStore::config().data(), none);
    }

    void testReplacementsRoundTripExactly_data()
    {
        QTest::addColumn<QString>("text");

        QTest::newRow("plain") << u"hello"_s;
        QTest::newRow("unicode") << u"é 🎉 日本語"_s;
        QTest::newRow("multiline") << u"a\nb"_s;
        QTest::newRow("trailing newlines") << u"a\nb\n\n"_s;
        QTest::newRow("surrounding spaces") << u"  a b  "_s;
        QTest::newRow("tabs and returns") << u"\ta\r\nb\t"_s;
        QTest::newRow("syntax characters") << u"[Group] key=value # not a comment ; \\ \"quoted\" 'single' $e"_s;
        QTest::newRow("looks like a list") << u"a,b,c"_s;
    }

    void testReplacementsRoundTripExactly()
    {
        QFETCH(QString, text);

        QList<StoredMatch> matches{{{}, text, text}};
        QVERIFY(MatchStore::save(MatchStore::config().data(), matches));
        QVERIFY(!matches[0].key.isEmpty());

        // Read back from disk, not from the in-memory copy.
        MatchStore::config()->reparseConfiguration();
        const QList<StoredMatch> loaded = MatchStore::load(MatchStore::config().data());
        QCOMPARE(loaded.size(), 1);
        QCOMPARE(loaded[0].trigger, text);
        QCOMPARE(loaded[0].replacement, text);
        QCOMPARE(loaded[0].key, matches[0].key);
    }

    void testSaveUpdatesAndDeletes()
    {
        QList<StoredMatch> matches{{{}, u"a"_s, u"one"_s}, {{}, u"b"_s, u"two"_s}};
        QVERIFY(MatchStore::save(MatchStore::config().data(), matches));
        const QString keyOfB = matches[1].key;

        matches.removeFirst();
        matches[0].replacement = u"changed"_s;
        matches.append({{}, u"c"_s, u"three"_s});
        QVERIFY(MatchStore::save(MatchStore::config().data(), matches));

        MatchStore::config()->reparseConfiguration();
        const QList<StoredMatch> loaded = MatchStore::load(MatchStore::config().data());
        QCOMPARE(loaded.size(), 2);
        for (const StoredMatch &match : loaded) {
            QCOMPARE(match.replacement, match.trigger == u"b"_s ? u"changed"_s : u"three"_s);
            if (match.trigger == u"b"_s) {
                QCOMPARE(match.key, keyOfB);
            }
        }
    }

    void testDeletedMatchesLeaveNothingInTheFile()
    {
        QList<StoredMatch> matches{{{}, u"a"_s, u"one"_s}, {{}, u"b"_s, u"two"_s}};
        QVERIFY(MatchStore::save(MatchStore::config().data(), matches));
        matches.removeFirst();
        QVERIFY(MatchStore::save(MatchStore::config().data(), matches));
        matches.clear();
        QVERIFY(MatchStore::save(MatchStore::config().data(), matches));

        QFile file(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/plasmakeyboardrc"_s);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray contents = file.readAll();
        QVERIFY2(!contents.contains("Match-") && !contents.contains("Trigger") && !contents.contains("Replacement"), contents.constData());
    }

    void testIncompleteGroupsAndOtherSettingsAreLeftAlone()
    {
        const KSharedConfig::Ptr shared = MatchStore::config();
        KConfig *config = shared.data();
        config->group(u"General"_s).writeEntry("vibrationMs", 42);
        config->group(u"Match-incomplete"_s).writeEntry("Trigger", u"x"_s);
        config->group(u"Other"_s).writeEntry("Trigger", u"y"_s);
        QList<StoredMatch> matches{{{}, u"a"_s, u"one"_s}};
        QVERIFY(MatchStore::save(config, matches));

        QCOMPARE(MatchStore::load(config).size(), 1);
        QCOMPARE(config->group(u"General"_s).readEntry("vibrationMs", 0), 42);
        QVERIFY(config->hasGroup(u"Other"_s));
        // The incomplete group is not a Match, so saving replaces it like any other stale one.
        QVERIFY(!config->hasGroup(u"Match-incomplete"_s));
        config->deleteGroup(u"General"_s);
        config->deleteGroup(u"Other"_s);
        config->sync();
    }
};

QTEST_GUILESS_MAIN(MatchStoreTest)

#include "matchstoretest.moc"
