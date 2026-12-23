/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "textexpansionkcm.h"

#include <KPluginMetaData>

#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

class TextExpansionKcmTest : public QObject
{
    Q_OBJECT

private:
    static void store(const QList<QPair<QString, QString>> &pairs)
    {
        QList<StoredMatch> matches;
        for (const auto &pair : pairs) {
            matches.append({{}, pair.first, pair.second});
        }
        QVERIFY(MatchStore::save(MatchStore::config().data(), matches));
    }

    static QStringList triggers(const TextExpansionModel &model)
    {
        QStringList triggers;
        for (int row = 0; row < model.count(); ++row) {
            triggers.append(model.matchAt(row).value(u"trigger"_s).toString());
        }
        return triggers;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        store({});
    }

    void testRowsAreSortedCaseInsensitively()
    {
        store({{u"b"_s, u"1"_s}, {u"C"_s, u"2"_s}});
        TextExpansionModel model(MatchStore::config());
        QCOMPARE(triggers(model), QStringList({u"b"_s, u"C"_s}));

        QVERIFY(model.addMatch(u" a "_s, u"3"_s) > 0);
        QCOMPARE(triggers(model), QStringList({u"a"_s, u"b"_s, u"C"_s}));
        QVERIFY(model.updateMatch(0, u"d"_s, u"3"_s));
        QCOMPARE(triggers(model), QStringList({u"b"_s, u"C"_s, u"d"_s}));
        QVERIFY(model.updateMatch(2, u"0"_s, u"3"_s));
        QCOMPARE(triggers(model), QStringList({u"0"_s, u"b"_s, u"C"_s}));
    }

    void testDuplicateTriggersAreRefused()
    {
        store({{u"a"_s, u"1"_s}, {u"b"_s, u"2"_s}});
        TextExpansionModel model(MatchStore::config());

        QCOMPARE(model.addMatch(u"a"_s, u"x"_s), -1);
        QCOMPARE(model.addMatch(u"  "_s, u"x"_s), -1);
        QCOMPARE(model.addMatch(u"c"_s, u""_s), -1);
        QVERIFY(!model.updateMatch(1, u"a"_s, u"x"_s));
        QVERIFY(model.updateMatch(1, u"b"_s, u"edited"_s));
        QCOMPARE(model.count(), 2);
    }

    void testEditsStayStagedUntilSaved()
    {
        store({{u"a"_s, u"1"_s}});
        TextExpansionModel model(MatchStore::config());
        const int id = model.addMatch(u"b"_s, u"2"_s);
        model.removeMatch(model.rowForId(model.matchAt(0).value(u"id"_s).toInt()));
        QVERIFY(model.isModified());
        QCOMPARE(MatchStore::load(MatchStore::config().data()).size(), 1);
        QCOMPARE(MatchStore::load(MatchStore::config().data())[0].trigger, u"a"_s);

        QVERIFY(model.save());
        QVERIFY(!model.isModified());
        QCOMPARE(MatchStore::load(MatchStore::config().data()).size(), 1);
        QCOMPARE(MatchStore::load(MatchStore::config().data())[0].trigger, u"b"_s);

        // The Match keeps its identifier, and editing it after saving updates it in place.
        QVERIFY(model.updateMatch(model.rowForId(id), u"b"_s, u"3"_s));
        QVERIFY(model.save());
        QCOMPARE(MatchStore::load(MatchStore::config().data()).size(), 1);
        QCOMPARE(MatchStore::load(MatchStore::config().data())[0].replacement, u"3"_s);
    }

    void testLoadDiscardsStagedEdits()
    {
        store({{u"a"_s, u"1"_s}});
        TextExpansionModel model(MatchStore::config());
        model.addMatch(u"b"_s, u"2"_s);

        model.load();
        QCOMPARE(triggers(model), QStringList{u"a"_s});
        QVERIFY(!model.isModified());
    }

    void testApplyAndDefaults()
    {
        TextExpansionKcm kcm(nullptr, KPluginMetaData());
        QVERIFY(!(kcm.buttons() & KQuickConfigModule::Default));
        QVERIFY(!kcm.needsSave());

        kcm.matchesModel()->addMatch(u"a"_s, u"b"_s);
        QVERIFY(kcm.needsSave());
        QVERIFY(MatchStore::load(MatchStore::config().data()).isEmpty());

        kcm.defaults();
        QCOMPARE(kcm.matchesModel()->count(), 1);
        kcm.save();
        QVERIFY(!kcm.needsSave());
        QCOMPARE(MatchStore::load(MatchStore::config().data()).size(), 1);
    }
};

QTEST_MAIN(TextExpansionKcmTest)

#include "textexpansionkcmtest.moc"
