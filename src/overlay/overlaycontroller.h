/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include "candidatemodel.h"
#include "overlaytrigger.h"

#include <QElapsedTimer>
#include <QKeyEvent>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <qqmlintegration.h>

#include <xkbcommon/xkbcommon-compose.h>

class InputPlugin;
class TextExpansionTrigger;

/*!
 * Central controller for overlay popups (diacritics, emoji, text expansion).
 *
 * Manages trigger registration, event dispatch, overlay lifecycle, and candidate population.
 * This class bridges C++ input handling with QML overlay views.
 *
 * Usage:
 * 1. Register triggers with registerTrigger()
 * 2. Feed input events via processKeyPress/Release/PreeditChanged/TextBeforeCursorChanged
 * 3. Connect to overlayVisibleChanged signal in QML
 * 4. Call commitCandidate() when user selects an option
 */
class OverlayController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("OverlayController is created in C++ and passed to QML.")

    /**
     * Whether an overlay popup is currently shown.
     */
    Q_PROPERTY(bool overlayVisible READ overlayVisible NOTIFY overlayVisibleChanged)

    /**
     * The trigger ID of the currently active overlay.
     */
    Q_PROPERTY(QString activeTriggerId READ activeTriggerId NOTIFY activeTriggerIdChanged)

    /**
     * The base text that triggered the overlay (e.g., "a" for diacritics).
     */
    Q_PROPERTY(QString pendingText READ pendingText NOTIFY pendingTextChanged)

    /**
     * Model of candidates for the current overlay.
     */
    Q_PROPERTY(CandidateModel *candidateModel READ candidateModel CONSTANT)

    /*!
     * Row of the Suggestion list the user has selected with the arrow keys, or -1 if none.
     *
     * Nothing is selected when the list opens or changes. Tab and Enter accept a Suggestion
     * only once a row is selected.
     */
    Q_PROPERTY(int selectedSuggestion READ selectedSuggestion NOTIFY selectedSuggestionChanged)

public:
    explicit OverlayController(InputPlugin *inputPlugin, QObject *parent = nullptr);
    ~OverlayController() override;

    /**
     * Register a trigger strategy.
     *
     * Takes ownership of the trigger. Multiple triggers can be active simultaneously;
     * they are evaluated in registration order.
     *
     * @param trigger The trigger to register.
     */
    void registerTrigger(OverlayTrigger *trigger);

    /**
     * Process a key press event.
     *
     * @param event The key event.
     * @return True if the event was consumed.
     */
    bool processKeyPress(QKeyEvent *event);

    /**
     * Process a key release event.
     *
     * @param event The key event.
     * @return True if the event was consumed.
     */
    bool processKeyRelease(QKeyEvent *event);

    /**
     * Process a preedit text change.
     *
     * @param preedit The new preedit text.
     * @return True if an overlay action was triggered.
     */
    bool processPreeditChanged(const QString &preedit);

    /*!
     * Process a forward-typing edit.
     *
     * @param text The full text before the cursor after the edit.
     * @return True if an overlay action was triggered.
     */
    bool processTextBeforeCursorChanged(const QString &text);

    bool overlayVisible() const;
    QString activeTriggerId() const;
    QString pendingText() const;
    CandidateModel *candidateModel() const;

    /**
     * Pending native scan code for release matching.
     */
    quint32 pendingNativeScanCode() const;

    /*!
     * The row of the Suggestion list selected with the arrow keys.
     *
     * @return The row in the candidate model, or -1 if none is selected.
     */
    int selectedSuggestion() const;

    /**
     * Get the associated InputPlugin for commits.
     */
    InputPlugin *inputPlugin() const;

public Q_SLOTS:
    /**
     * Commit the candidate at the given index.
     *
     * @param index Row index in the candidate model.
     */
    void commitCandidate(int index);

    /**
     * Commit arbitrary text.
     *
     * @param text The text to commit.
     */
    void commitText(const QString &text);

    /**
     * Cancel the current overlay without committing.
     *
     * The base character that was committed on key-press remains in the text field
     * unchanged. No text modifications are performed by this method.
     */
    void cancelOverlay();

    /**
     * Notify the controller that the surrounding text (and therefore cursor position) has
     * changed.
     *
     * Called from InputMethodConnection whenever the compositor reports a surrounding-text
     * update. The controller distinguishes changes caused by its own commit_string
     * operations from external cursor movements (e.g. the user tapping elsewhere in the
     * text field). If an external cursor movement is detected while an overlay or hold
     * timer is active, the overlay/timer is cancelled since it is no longer relevant to
     * the new cursor position.
     */
    void handleSurroundingTextChanged();

    /*! Forget the last-seen text, e.g. when focus moves to a different text field. */
    void resetTextTracking();

    /**
     * Open the overlay with the given trigger and candidates.
     *
     * @param triggerId The trigger that activated.
     * @param baseText The base/pending text.
     * @param candidates The candidate options.
     */
    void openOverlay(const QString &triggerId, const QString &baseText, const QStringList &candidates);

Q_SIGNALS:
    /**
     * Emitted when an overlay should be shown.
     *
     * @param triggerId Which trigger type is active.
     * @param baseText The text that triggered the overlay.
     */
    void overlayRequested(const QString &triggerId, const QString &baseText);

    void overlayVisibleChanged();
    void activeTriggerIdChanged();
    void pendingTextChanged();
    /*! Emitted when another row of the Suggestion list is selected, or none is any more. */
    void selectedSuggestionChanged();

    /**
     * Emitted when a navigation key (arrow or Enter) is pressed while the overlay is visible.
     *
     * @param key The Qt key code (e.g. Qt::Key_Left, Qt::Key_Return).
     */
    void overlayNavigationKeyPressed(int key);

private Q_SLOTS:
    void handleTimerExpired();
    void handleOverlayGraceTimer();

private:
    void executeAction(const OverlayTriggerResult &result, OverlayTrigger *trigger);
    void resetState();

    /*!
     * Whether the current text field may have overlays and text expansion.
     *
     * @return False in terminals, where neither key presses nor text updates are acted on.
     */
    bool overlaysAllowed() const;

    /*!
     * Whether the Suggestion list is the overlay currently shown.
     *
     * @return True if the list is visible; false if nothing, or another trigger's overlay, is shown.
     */
    bool suggestionListActive() const;

    /*!
     * Show or update the Suggestion list for a partly typed Trigger.
     *
     * Leaves the held-key state used by long press untouched, and does not replace a
     * diacritics overlay that is already open. Closes the list if nothing matches.
     *
     * @param trigger The text expansion trigger that supplies the Suggestions.
     * @param prefix The part of a Trigger the user has typed so far.
     */
    void openSuggestionList(TextExpansionTrigger *trigger, const QString &prefix);

    /*!
     * Hide the Suggestion list and forget its state, if it is the overlay shown.
     *
     * Unlike cancelOverlay(), this keeps the held-key state used by long press, so a
     * key that is still held can go on to open the diacritics overlay.
     */
    void closeSuggestionList();

    /*!
     * Handle a key press while the Suggestion list is shown.
     *
     * Up and Down move the selection, Tab and Enter accept the selected Suggestion, and
     * Escape hides the list until the next word. Anything else, including Tab and Enter
     * with nothing selected, is left to normal typing and keeps the list open.
     *
     * @param event The key press.
     * @return True if the key was consumed and must not reach the client.
     */
    bool handleSuggestionKeyPress(const QKeyEvent *event);

    /*!
     * Accept the Suggestion in the given row, replacing the typed prefix with its Replacement.
     *
     * Does nothing but hide the list if anything it was built from has changed since: the
     * context, cursor, selection, text before the cursor, or the Matches.
     *
     * @param index Row of the Suggestion in the candidate model.
     */
    void acceptSuggestion(int index);

    /*!
     * Change the selected row of the Suggestion list.
     *
     * @param index The new row, or -1 for none.
     */
    void setSelectedSuggestion(int index);

    /*!
     * The text before the cursor in the current context.
     *
     * @return The text up to the cursor, or an empty string without a context.
     */
    QString textBeforeCursor() const;
    void setOverlayVisible(bool visible);

    InputPlugin *m_inputPlugin = nullptr;
    QList<OverlayTrigger *> m_triggers;
    CandidateModel *m_candidateModel = nullptr;

    /*! The most Suggestions the Suggestion list shows; further matches are only counted. */
    static constexpr int MaxSuggestions = 3;

    /*! The text expansion trigger, which supplies the Suggestions; null until registered. */
    TextExpansionTrigger *m_textExpansion = nullptr;

    /*! The selected row of the Suggestion list, or -1 for none. */
    int m_selectedSuggestion = -1;

    /*! Set by Escape: no Suggestion list until the next whitespace, cursor move or context change. */
    bool m_suggestionsSuppressed = false;

    /*!
     * Native scan codes of consumed key presses whose release is still to come.
     *
     * A consumed press never reached the client, so its release must not either, nor any
     * repeats while the key is held.
     */
    QSet<quint32> m_consumedKeyReleases;

    /*! The typed part of a Trigger the Suggestion list was built for; empty when it is not shown. */
    QString m_suggestionPrefix;

    /*!
     * The text before the cursor when the Suggestion list was built.
     *
     * Accepting a Suggestion must check the text is still this, so a stale list never edits text.
     */
    QString m_suggestionBeforeCursor;

    QTimer m_holdTimer;
    QTimer m_overlayGraceTimer;
    bool m_overlayVisible = false;
    QString m_activeTriggerId;
    QString m_pendingText;
    quint32 m_pendingNativeScanCode = 0;
    bool m_swallowNextRelease = false;
    quint32 m_ignoreReleaseNativeScanCode = 0;

    /**
     * Tracks whether the pending key was released while the overlay was still open.
     *
     * This scenario is likely when the user long-presses a key to open the overlay, then
     * releases the key after the overlay is shown but before selecting a candidate.
     */
    bool m_pendingKeyReleased = false;

    /** The trigger that is currently timing (for long-press). */
    OverlayTrigger *m_pendingTrigger = nullptr;

    /**
     * Native scan code of the key currently being repeated. 0 when idle.
     */
    quint32 m_repeatNativeScanCode = 0;

    /**
     * Number of compositor surrounding-text echo events the controller is still
     * waiting to receive as a consequence of its own commit_string operations.
     *
     * Only commit_string causes the compositor to send a surrounding_text
     * event back to the input method. delete_surrounding_text does not.
     *
     * While this counter is non-zero the next incoming surrounding_text event
     * is treated as self-caused and the counter is decremented rather than
     * cancelling the active overlay.
     *
     * When the counter reaches zero, m_surroundingTextSettleTimer is used as
     * a fallback: any surrounding_text event that arrives while the timer is
     * still running is also treated as a self-caused echo. This handles clients
     * that send more than one update per commit_string (e.g. Firefox, Chromium,
     * VS Code), where a cursor-position comparison is unreliable because those
     * clients report a shifted surrounding-text window after text insertion.
     */
    int m_pendingSurroundingTextUpdates = 0;

    /**
     * Single-shot timer that suppresses spurious surrounding_text echoes after
     * a commit_string.
     *
     * Some clients (Firefox, Chromium, VS Code, …) send two or more
     * surrounding_text events in response to a single commit_string. Once the
     * primary credit counter (m_pendingSurroundingTextUpdates) is exhausted,
     * events arriving while this timer is still active are treated as
     * self-caused echoes rather than external cursor moves.
     *
     * The interval (see SURROUNDING_TEXT_SETTLE_DELAY_MS) is chosen to be:
     *   - long enough for all compositor echoes to arrive (Wayland roundtrips
     *     on a local session are typically < 5 ms)
     *   - short enough not to mask genuine user interactions (well under
     *     the long-press threshold)
     */
    QTimer m_surroundingTextSettleTimer;

    /*!
     * Runs briefly after we commit a Replacement, while its echo must not count as typing.
     *
     * Separate from the settle timer, which also runs after forwarding a key the user typed.
     */
    QTimer m_replacementEchoTimer;

    /*! The last surrounding text received, used to tell typing from cursor moves. */
    QString m_lastSurroundingText;

    /*! The part of the last surrounding text that was before the cursor. */
    QString m_lastBeforeCursor;

    /*! Whether the last-seen text belongs to the current text field, so it can be compared with. */
    bool m_haveTextBaseline = false;

    /*! Time since the surrounding text itself, rather than only the cursor, last changed. */
    QElapsedTimer m_lastTextChange;

    /**
     * XKB compose state machine for handling client-side compose sequences (e.g.
     * Multi_key + t + m → ™). The controller processes compose sequences locally so that
     * the intermediate keys (e.g. Multi_key, t) can be consumed and not forwarded to the
     * client, while only the final composed result (e.g. ™) is sent via commit_string.
     */
    xkb_context *m_xkbContext = nullptr;

    /**
     * XKB compose table compiled from the system locale, used to initialize the compose state.
     */
    xkb_compose_table *m_xkbComposeTable = nullptr;

    /**
     * XKB compose state initialized from the compose table, used to track the current
     * compose sequence and produce the final composed result.
     */
    xkb_compose_state *m_xkbComposeState = nullptr;
};
