/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "overlay/textexpansiontrigger.h"
#include "matchstore.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDateTime>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

class TextExpansionTriggerTest : public QObject
{
    Q_OBJECT

private:
    /*! Store Matches given as alternating Triggers and Replacements, replacing all others. */
    void writeMatches(const QStringList &pairs)
    {
        QList<StoredMatch> matches;
        for (int i = 0; i + 1 < pairs.size(); i += 2) {
            matches.append({{}, pairs.at(i), pairs.at(i + 1)});
        }
        QVERIFY(MatchStore::save(MatchStore::config().data(), matches));
    }

    /*! Type @p text before the cursor and return what the trigger asks the controller to do. */
    OverlayTriggerResult typed(TextExpansionTrigger &trigger, const QString &text)
    {
        return trigger.processEvent(OverlayInputEvent::TextBeforeCursorChanged, nullptr, text, nullptr);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        writeMatches({});
    }

    void testExpandsTrigger()
    {
        writeMatches({u":caf"_s, u"café 🎉"_s, u":sig"_s, u"Kind regards,\nKristen\n"_s});
        TextExpansionTrigger trigger;

        OverlayTriggerResult result = typed(trigger, u"hello :caf"_s);
        QCOMPARE(result.action, OverlayAction::ReplaceText);
        QCOMPARE(result.deleteBeforeCursor, 4);
        QCOMPARE(result.commitText, u"café 🎉"_s);

        result = typed(trigger, u":sig"_s);
        QCOMPARE(result.action, OverlayAction::ReplaceText);
        QCOMPARE(result.commitText, u"Kind regards,\nKristen\n"_s);
    }

    void testDeleteLengthIsInUtf8Bytes()
    {
        writeMatches({u":café"_s, u"coffee"_s, u"🎉🎉"_s, u"party"_s});
        TextExpansionTrigger trigger;

        // The Wayland protocol counts bytes: é takes two, each emoji four.
        QCOMPARE(typed(trigger, u"x :café"_s).deleteBeforeCursor, 6);
        QCOMPARE(typed(trigger, u"🎉🎉"_s).deleteBeforeCursor, 8);
    }

    void testNoMatchesMeansNothingExpands()
    {
        TextExpansionTrigger trigger;

        QCOMPARE(typed(trigger, u":caf"_s).action, OverlayAction::None);
    }

    void testMatchingRules()
    {
        writeMatches({u"Abc"_s, u"upper"_s, u"bar"_s, u"short"_s, u"foo bar"_s, u"long"_s});
        TextExpansionTrigger trigger;

        // Case-sensitive
        QCOMPARE(typed(trigger, u"abc"_s).action, OverlayAction::None);
        QCOMPARE(typed(trigger, u"Abc"_s).commitText, u"upper"_s);

        // At the start of the text or after whitespace only
        QCOMPARE(typed(trigger, u"xAbc"_s).action, OverlayAction::None);
        QCOMPARE(typed(trigger, u"x Abc"_s).commitText, u"upper"_s);
        QCOMPARE(typed(trigger, u"x\nAbc"_s).commitText, u"upper"_s);

        // Longest match wins
        const OverlayTriggerResult result = typed(trigger, u"foo bar"_s);
        QCOMPARE(result.commitText, u"long"_s);
        QCOMPARE(result.deleteBeforeCursor, 7);
        QCOMPARE(typed(trigger, u"foo  bar"_s).commitText, u"short"_s);
    }

    void testVariablesExpand()
    {
        writeMatches({u":d"_s, u"{{date}}"_s, u":t"_s, u"{{time}}"_s, u":dt"_s, u"{{datetime}} / {{date}}"_s});
        TextExpansionTrigger trigger;

        const QLocale locale;
        const QDateTime before = QDateTime::currentDateTime();
        const QString date = typed(trigger, u":d"_s).commitText;
        const QString time = typed(trigger, u":t"_s).commitText;
        const QString both = typed(trigger, u":dt"_s).commitText;
        const QDateTime after = QDateTime::currentDateTime();

        // Allow for the clock ticking over between the snapshot and the expansion.
        QVERIFY(date == locale.toString(before.date(), QLocale::ShortFormat) || date == locale.toString(after.date(), QLocale::ShortFormat));
        QVERIFY(time == locale.toString(before.time(), QLocale::ShortFormat) || time == locale.toString(after.time(), QLocale::ShortFormat));
        const QString datetimeBefore = locale.toString(before, QLocale::ShortFormat) + u" / "_s + locale.toString(before.date(), QLocale::ShortFormat);
        const QString datetimeAfter = locale.toString(after, QLocale::ShortFormat) + u" / "_s + locale.toString(after.date(), QLocale::ShortFormat);
        QVERIFY(both == datetimeBefore || both == datetimeAfter);
    }

    void testOtherBraceFormsAndCursorMarkerStayLiteral()
    {
        writeMatches({u":single"_s, u"{date} {time} {datetime}"_s, u":unknown"_s, u"{{foo}}"_s, u":cursor"_s, u"a$|$b"_s});
        TextExpansionTrigger trigger;

        QCOMPARE(typed(trigger, u":single"_s).commitText, u"{date} {time} {datetime}"_s);
        QCOMPARE(typed(trigger, u":unknown"_s).commitText, u"{{foo}}"_s);
        QCOMPARE(typed(trigger, u":cursor"_s).commitText, u"a$|$b"_s);
    }

    void testPartialMatchOpensOverlay()
    {
        writeMatches({u":hello"_s, u"Hello there"_s});
        TextExpansionTrigger trigger;

        QCOMPARE(typed(trigger, u":he"_s).action, OverlayAction::OpenOverlay);
        QCOMPARE(trigger.candidates(u":he"_s), QStringList{u"Hello there"_s});
    }

    void testSuggestionsNeedTwoCharacters()
    {
        writeMatches({u":hello"_s, u"Hello there"_s, u"hat"_s, u"A hat"_s});
        TextExpansionTrigger trigger;

        // One typed character is not enough, even though it starts a Trigger.
        QCOMPARE(typed(trigger, u":"_s).action, OverlayAction::None);
        QCOMPARE(typed(trigger, u"h"_s).action, OverlayAction::None);

        OverlayTriggerResult result = typed(trigger, u":h"_s);
        QCOMPARE(result.action, OverlayAction::OpenOverlay);
        QCOMPARE(result.query, u":h"_s);
        QCOMPARE(typed(trigger, u"ha"_s).query, u"ha"_s);
    }

    void testSuggestionsUseLongestPrefixAfterWhitespace()
    {
        writeMatches({u"foo bar"_s, u"Long"_s, u"bar baz"_s, u"Short"_s});
        TextExpansionTrigger trigger;

        // "foo b" begins at the start of the text, so it beats "b".
        QCOMPARE(typed(trigger, u"foo b"_s).query, u"foo b"_s);
        // The Trigger is found after earlier text.
        QCOMPARE(typed(trigger, u"say foo ba"_s).query, u"foo ba"_s);
        // Only a prefix that starts after whitespace counts.
        trigger.reset();
        QCOMPARE(typed(trigger, u"xfoo b"_s).action, OverlayAction::None);
        QCOMPARE(typed(trigger, u"xfoo ba"_s).query, u"ba"_s);
        // Case-sensitive.
        trigger.reset();
        QCOMPARE(typed(trigger, u"lo"_s).action, OverlayAction::None);
    }

    void testSuggestionsAreProperPrefixesInTriggerOrder()
    {
        writeMatches({u":sign"_s, u"Signature"_s, u":sig"_s, u"Kind regards"_s, u":sigh"_s, u"Sigh"_s, u":zzz"_s, u"unrelated"_s});
        TextExpansionTrigger trigger;

        const QList<TextExpansionTrigger::Suggestion> suggestions = trigger.suggestions(u":si"_s);
        QCOMPARE(suggestions.size(), 3);
        QCOMPARE(suggestions.at(0).trigger, u":sig"_s);
        QCOMPARE(suggestions.at(1).trigger, u":sigh"_s);
        QCOMPARE(suggestions.at(2).trigger, u":sign"_s);
        QCOMPARE(suggestions.at(0).replacement, u"Kind regards"_s);

        // A Trigger equal to the prefix expands instead of being suggested.
        const QList<TextExpansionTrigger::Suggestion> longer = trigger.suggestions(u":sig"_s);
        QCOMPARE(longer.size(), 2);
        QCOMPARE(longer.at(0).trigger, u":sigh"_s);
        QCOMPARE(typed(trigger, u":sig"_s).action, OverlayAction::ReplaceText);

        QVERIFY(trigger.suggestions(u":x"_s).isEmpty());
        QVERIFY(trigger.suggestions({}).isEmpty());
    }

    void testSuggestionsKeepVariablesLiteral()
    {
        writeMatches({u":today"_s, u"It is {{date}}"_s});
        TextExpansionTrigger trigger;

        const QList<TextExpansionTrigger::Suggestion> suggestions = trigger.suggestions(u":to"_s);
        QCOMPARE(suggestions.size(), 1);
        QCOMPARE(suggestions.first().replacement, u"It is {{date}}"_s);
    }

    void testUnicodeCharactersCountOnce()
    {
        writeMatches({u"🎉🎉party"_s, u"Party!"_s, u"éa tail"_s, u"Accent"_s});
        TextExpansionTrigger trigger;

        // One emoji is a single character, however many UTF-16 units it takes.
        QCOMPARE(typed(trigger, u"🎉"_s).action, OverlayAction::None);
        QCOMPARE(typed(trigger, u"🎉🎉"_s).query, u"🎉🎉"_s);
        QCOMPARE(typed(trigger, u"éa"_s).query, u"éa"_s);
    }

    void testListIsClosedOnlyAfterItWasRequested()
    {
        writeMatches({u":hello"_s, u"Hello there"_s});
        TextExpansionTrigger trigger;

        // Typing that never matched must not claim to close anything.
        QCOMPARE(typed(trigger, u"plain"_s).action, OverlayAction::None);

        QCOMPARE(typed(trigger, u":he"_s).action, OverlayAction::OpenOverlay);
        QCOMPARE(typed(trigger, u":hel"_s).action, OverlayAction::OpenOverlay);
        QCOMPARE(typed(trigger, u":hex"_s).action, OverlayAction::CloseOverlay);
        // It is closed once, not on every later edit.
        QCOMPARE(typed(trigger, u":hexy"_s).action, OverlayAction::None);

        // A reset forgets the list.
        QCOMPARE(typed(trigger, u":he"_s).action, OverlayAction::OpenOverlay);
        trigger.reset();
        QCOMPARE(typed(trigger, u":hex"_s).action, OverlayAction::None);
    }

    void testCompletingTriggerEndsList()
    {
        writeMatches({u":hi"_s, u"Hello"_s, u":hit"_s, u"Strike"_s});
        TextExpansionTrigger trigger;

        // ":h" suggests both, then the exact ":hi" expands and the list is not closed twice.
        QCOMPARE(typed(trigger, u":h"_s).action, OverlayAction::OpenOverlay);
        QCOMPARE(typed(trigger, u":hi"_s).action, OverlayAction::ReplaceText);
        QCOMPARE(typed(trigger, u":hix"_s).action, OverlayAction::None);
    }

    void testMatchesChangedIsEmittedOnReload()
    {
        writeMatches({u"a"_s, u"one"_s});
        TextExpansionTrigger trigger;

        QSignalSpy spy(&trigger, &TextExpansionTrigger::matchesChanged);
        trigger.loadMatches();
        QCOMPARE(spy.count(), 1);
    }

    /*! Another process saving Matches takes effect without a restart. */
    void testReloadsWhenConfigFileChanges()
    {
        TextExpansionTrigger trigger;
        QSignalSpy spy(&trigger, &TextExpansionTrigger::matchesChanged);

        // A separate KConfig stands in for the settings page's process.
        const auto saveElsewhere = [](const QStringList &pairs) {
            KConfig other(u"plasmakeyboardrc"_s, KConfig::SimpleConfig);
            QList<StoredMatch> matches;
            for (int i = 0; i + 1 < pairs.size(); i += 2) {
                matches.append({{}, pairs.at(i), pairs.at(i + 1)});
            }
            QVERIFY(MatchStore::save(&other, matches));
        };

        saveElsewhere({u"a"_s, u"one"_s});
        QTRY_COMPARE(typed(trigger, u"a"_s).commitText, u"one"_s);
        saveElsewhere({u"a"_s, u"two"_s, u"b"_s, u"new"_s});
        QTRY_COMPARE(typed(trigger, u"a"_s).commitText, u"two"_s);
        QCOMPARE(typed(trigger, u"b"_s).commitText, u"new"_s);
        saveElsewhere({});
        QTRY_COMPARE(typed(trigger, u"a"_s).action, OverlayAction::None);
        QVERIFY(spy.count() >= 3);
    }

    void testLoadMatchesPicksUpChanges()
    {
        writeMatches({u"a"_s, u"one"_s});
        TextExpansionTrigger trigger;
        QCOMPARE(typed(trigger, u"a"_s).commitText, u"one"_s);

        writeMatches({u"a"_s, u"two"_s, u"b"_s, u"new"_s});
        trigger.loadMatches();
        QCOMPARE(typed(trigger, u"a"_s).commitText, u"two"_s);
        QCOMPARE(typed(trigger, u"b"_s).commitText, u"new"_s);

        writeMatches({});
        trigger.loadMatches();
        QCOMPARE(typed(trigger, u"a"_s).action, OverlayAction::None);
    }
};

QTEST_GUILESS_MAIN(TextExpansionTriggerTest)

#include "textexpansiontriggertest.moc"
