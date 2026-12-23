/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include "overlaytrigger.h"

#include <KDirWatch>
#include <KSharedConfig>

#include <QHash>

/*!
 * Overlay trigger that replaces typed Triggers with their Replacements.
 *
 * Detects configured Triggers before the cursor and immediately substitutes
 * the Replacement of the matching Match. While a Trigger is only partly typed
 * it asks for the Suggestion list to be shown instead. The Matches are reloaded
 * whenever the configuration file changes.
 */
class TextExpansionTrigger : public OverlayTrigger
{
    Q_OBJECT

public:
    /*!
     * A Match offered while its Trigger is only partly typed.
     */
    struct Suggestion {
        /*! The full Trigger of the Match. */
        QString trigger;
        /*! The Replacement as configured, with Variables not yet expanded. */
        QString replacement;
    };

    /*! The fewest characters of a Trigger the user must have typed before Suggestions appear. */
    static constexpr int MinimumPrefixLength = 2;

    explicit TextExpansionTrigger(QObject *parent = nullptr);
    ~TextExpansionTrigger() override = default;

    QString triggerId() const override;
    QString displayName() const override;

    // clang-format off
    OverlayTriggerResult processEvent(OverlayInputEvent eventType,
                                            const QKeyEvent *keyEvent,
                                            const QString &text,
                                            OverlayController *controller) override;
    // clang-format on

    void reset() override;
    bool isEnabled() const override;
    QStringList candidates(const QString &baseText) const override;

    /*!
     * Read the Matches from the configuration, replacing the previously loaded ones.
     *
     * Called again by the trigger itself whenever the configuration changes.
     */
    void loadMatches();

    /*!
     * Find the part of the text before the cursor that is the start of a Trigger.
     *
     * The prefix must begin at the start of the text or after whitespace, hold at
     * least MinimumPrefixLength characters, and be shorter than some Trigger.
     * The longest such prefix wins.
     *
     * @param text The text before the cursor.
     * @return The typed prefix, or an empty string if no Trigger could be completed.
     */
    QString typedPrefix(const QString &text) const;

    /*!
     * Find the Matches whose Trigger the typed prefix is the start of.
     *
     * A Trigger equal to the prefix is not included, since that one expands
     * immediately instead of being suggested.
     *
     * @param prefix The part of a Trigger the user has typed so far.
     * @return The Suggestions, ordered by Trigger so the order is stable.
     */
    QList<Suggestion> suggestions(const QString &prefix) const;

    /*!
     * Replace supported Variables in a Replacement with their current values.
     *
     * Supported variables are {{date}}, {{time}} and {{datetime}}, formatted using
     * the current locale's short format. Anything else, including single-brace
     * forms, unknown names and the reserved `$|$` marker, is left as literal text.
     *
     * @param replacement The Replacement text as configured by the user.
     * @return The Replacement with all supported Variables substituted.
     */
    static QString expandVariables(const QString &replacement);

Q_SIGNALS:
    /*! Emitted after the Matches were reloaded, so anything derived from the old ones is stale. */
    void matchesChanged();

private:
    /*!
     * Check if the text ends with any known Trigger and return the matching Trigger.
     *
     * @param text The text before the cursor.
     * @return The matching Trigger if found, otherwise an empty string.
     */
    QString findMatchingTrigger(const QString &text) const;

    /*! Re-read the configuration file and reload the Matches from it. */
    void reloadConfig();

    /*! The configuration the Matches are read from. */
    KSharedConfig::Ptr m_config;

    /*!
     * Watches the configuration file itself. KConfigWatcher relies on a D-Bus signal, which does
     * not arrive when the keyboard and its settings run inside a Flatpak sandbox.
     */
    KDirWatch m_configFileWatch;

    /*! The Replacement of each Trigger, with Variables not yet expanded. */
    QHash<QString, QString> m_replacements;

    /*! Length of the longest Trigger in UTF-16 units, which bounds the search for a typed prefix. */
    qsizetype m_longestTrigger = 0;

    /*! Whether the last event asked the controller to show the Suggestion list, so it knows to close it. */
    bool m_listRequested = false;
};
