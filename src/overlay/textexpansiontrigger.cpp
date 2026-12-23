/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "textexpansiontrigger.h"

#include "logging.h"
#include "matchstore.h"
#include "overlaycontroller.h"

#include <KLocalizedString>

#include <QDateTime>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

TextExpansionTrigger::TextExpansionTrigger(QObject *parent)
    : OverlayTrigger(parent)
    , m_config(MatchStore::config())
{
    // The file may not exist yet, and saving replaces it rather than writing in place.
    connect(&m_configFileWatch, &KDirWatch::dirty, this, &TextExpansionTrigger::reloadConfig);
    connect(&m_configFileWatch, &KDirWatch::created, this, &TextExpansionTrigger::reloadConfig);
    connect(&m_configFileWatch, &KDirWatch::deleted, this, &TextExpansionTrigger::reloadConfig);
    m_configFileWatch.addFile(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QLatin1Char('/') + m_config->name());
    loadMatches();
}

QString TextExpansionTrigger::triggerId() const
{
    return QStringLiteral("textexpansion");
}

QString TextExpansionTrigger::displayName() const
{
    return i18nc("@label Name of the text expansion overlay trigger", "Text Expansion");
}

// clang-format off
OverlayTriggerResult TextExpansionTrigger::processEvent(OverlayInputEvent eventType,
                                                              const QKeyEvent *keyEvent,
                                                              const QString &text,
                                                              OverlayController *controller)
// clang-format on
{
    Q_UNUSED(keyEvent)
    Q_UNUSED(controller)

    OverlayTriggerResult result;

    switch (eventType) {
    case OverlayInputEvent::TextBeforeCursorChanged: {
        // `text` is the text before the cursor.
        //
        // Check if the text has an exact match for any known Trigger.
        const QString trigger = findMatchingTrigger(text);
        if (!trigger.isEmpty()) {
            // The replacement also ends any list we asked for.
            m_listRequested = false;
            result.action = OverlayAction::ReplaceText;
            result.deleteBeforeCursor = trigger.toUtf8().size();
            result.commitText = expandVariables(m_replacements.value(trigger));
            break;
        }

        // Offer Suggestions while a Trigger is only partly typed.
        const QString prefix = typedPrefix(text);
        if (!prefix.isEmpty()) {
            result.action = OverlayAction::OpenOverlay;
            result.query = prefix;
            m_listRequested = true;
        } else if (m_listRequested) {
            // Only close a list we asked for; another trigger's overlay is not ours to dismiss.
            result.action = OverlayAction::CloseOverlay;
            m_listRequested = false;
        }
        break;
    }

    case OverlayInputEvent::KeyPress:
    case OverlayInputEvent::KeyRelease:
    case OverlayInputEvent::PreeditChanged:
    case OverlayInputEvent::TimerExpired:
        // Not used
        break;
    }

    return result;
}

QString TextExpansionTrigger::expandVariables(const QString &replacement)
{
    if (!replacement.contains(QLatin1String("{{"))) {
        return replacement;
    }

    const QDateTime now = QDateTime::currentDateTime();
    const QLocale locale;

    // A single pass keeps substituted values from being scanned again, and leaves unknown names literal.
    static const QRegularExpression variablePattern(QStringLiteral("\\{\\{(date|time|datetime)\\}\\}"));
    QString result;
    qsizetype last = 0;
    for (auto it = variablePattern.globalMatch(replacement); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        const QString name = match.captured(1);
        result.append(QStringView(replacement).mid(last, match.capturedStart() - last));
        if (name == QLatin1String("date")) {
            result.append(locale.toString(now.date(), QLocale::ShortFormat));
        } else if (name == QLatin1String("time")) {
            result.append(locale.toString(now.time(), QLocale::ShortFormat));
        } else {
            result.append(locale.toString(now, QLocale::ShortFormat));
        }
        last = match.capturedEnd();
    }
    result.append(QStringView(replacement).mid(last));
    return result;
}

void TextExpansionTrigger::reset()
{
    m_listRequested = false;
}

bool TextExpansionTrigger::isEnabled() const
{
    // TODO: Check if plasma-keyboard is enabled instead of hardcoding true?
    return true;
}

QStringList TextExpansionTrigger::candidates(const QString &baseText) const
{
    QStringList replacements;
    for (const Suggestion &suggestion : suggestions(baseText)) {
        replacements.append(suggestion.replacement);
    }
    return replacements;
}

QList<TextExpansionTrigger::Suggestion> TextExpansionTrigger::suggestions(const QString &prefix) const
{
    QList<Suggestion> found;
    if (prefix.isEmpty()) {
        return found;
    }

    for (auto it = m_replacements.cbegin(); it != m_replacements.cend(); ++it) {
        // A Trigger equal to the prefix expands immediately, so it is never a Suggestion.
        if (it.key().size() > prefix.size() && it.key().startsWith(prefix)) {
            found.append({it.key(), it.value()});
        }
    }
    std::sort(found.begin(), found.end(), [](const Suggestion &a, const Suggestion &b) {
        return a.trigger < b.trigger;
    });
    return found;
}

void TextExpansionTrigger::reloadConfig()
{
    m_config->reparseConfiguration();
    loadMatches();
}

void TextExpansionTrigger::loadMatches()
{
    m_replacements.clear();
    m_longestTrigger = 0;

    // Duplicate Triggers all load, but only one of them is used.
    for (const StoredMatch &match : MatchStore::load(m_config.data())) {
        if (!m_replacements.contains(match.trigger)) {
            m_replacements.insert(match.trigger, match.replacement);
            m_longestTrigger = std::max(m_longestTrigger, match.trigger.size());
        }
    }

    Q_EMIT matchesChanged();
}

QString TextExpansionTrigger::typedPrefix(const QString &text) const
{
    // No Trigger is longer than m_longestTrigger, so no earlier start can be a prefix of one.
    // Starting from the earliest candidate means the first hit is the longest prefix.
    for (qsizetype start = std::max<qsizetype>(0, text.size() - m_longestTrigger); start < text.size(); ++start) {
        if (start != 0 && !text.at(start - 1).isSpace()) {
            continue;
        }

        const QString prefix = text.mid(start);
        // Count characters rather than UTF-16 units, so one emoji is one character.
        if (prefix.toUcs4().size() < MinimumPrefixLength) {
            // Every later start is shorter still.
            return {};
        }
        if (!suggestions(prefix).isEmpty()) {
            return prefix;
        }
    }
    return {};
}

QString TextExpansionTrigger::findMatchingTrigger(const QString &text) const
{
    // Check if text ends with any known Trigger
    // We check longest matches first for proper precedence
    QList<QString> triggers = m_replacements.keys();
    std::sort(triggers.begin(), triggers.end(), [](const QString &a, const QString &b) {
        return a.length() > b.length();
    });

    for (const auto &trigger : triggers) {
        if (text.endsWith(trigger)) {
            // Ensure it's a word boundary (start of string or preceded by space)
            const int pos = text.length() - trigger.length();
            if (pos == 0 || text.at(pos - 1).isSpace()) {
                return trigger;
            }
        }
    }

    return {};
}

#include "moc_textexpansiontrigger.cpp"
