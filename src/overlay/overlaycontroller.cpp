/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "overlaycontroller.h"

#include "inputplugin.h"
#include "logging.h"
#include "overlaytrigger.h"
#include "textexpansiontrigger.h"

#include <algorithm>

OverlayController::OverlayController(InputPlugin *inputPlugin, QObject *parent)
    : QObject(parent)
    , m_inputPlugin(inputPlugin)
    , m_candidateModel(new CandidateModel(this))
{
    m_holdTimer.setSingleShot(true);
    connect(&m_holdTimer, &QTimer::timeout, this, &OverlayController::handleTimerExpired);

    m_overlayGraceTimer.setSingleShot(true);
    connect(&m_overlayGraceTimer, &QTimer::timeout, this, &OverlayController::handleOverlayGraceTimer);

    // The settle timer is a single-shot guard that absorbs extra surrounding_text
    // echoes from clients that send more than one event per commit_string.
    // 100 ms is well above any realistic Wayland roundtrip but well below the
    // long-press threshold, so genuine external cursor moves are not masked.
    static constexpr int SURROUNDING_TEXT_SETTLE_DELAY_MS = 100;
    m_surroundingTextSettleTimer.setSingleShot(true);
    m_surroundingTextSettleTimer.setInterval(SURROUNDING_TEXT_SETTLE_DELAY_MS);
    m_replacementEchoTimer.setSingleShot(true);
    m_replacementEchoTimer.setInterval(SURROUNDING_TEXT_SETTLE_DELAY_MS);

    // Initialize XKB compose state machine using the system locale.
    m_xkbContext = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (m_xkbContext) {
        const char *locale = setlocale(LC_CTYPE, nullptr);
        if (!locale || locale[0] == '\0') {
            locale = "C";
        }
        m_xkbComposeTable = xkb_compose_table_new_from_locale(m_xkbContext, locale, XKB_COMPOSE_COMPILE_NO_FLAGS);
        if (m_xkbComposeTable) {
            m_xkbComposeState = xkb_compose_state_new(m_xkbComposeTable, XKB_COMPOSE_STATE_NO_FLAGS);
        }
    }
}

OverlayController::~OverlayController()
{
    if (m_xkbComposeState)
        xkb_compose_state_unref(m_xkbComposeState);
    if (m_xkbComposeTable)
        xkb_compose_table_unref(m_xkbComposeTable);
    if (m_xkbContext)
        xkb_context_unref(m_xkbContext);
}

void OverlayController::registerTrigger(OverlayTrigger *trigger)
{
    if (!trigger) {
        return;
    }
    trigger->setParent(this);
    m_triggers.append(trigger);

    // Suggestions built from Matches that have since changed must not outlive them.
    if (auto *textExpansion = qobject_cast<TextExpansionTrigger *>(trigger)) {
        m_textExpansion = textExpansion;
        connect(textExpansion, &TextExpansionTrigger::matchesChanged, this, &OverlayController::closeSuggestionList);
    }
}

bool OverlayController::processKeyPress(QKeyEvent *event)
{
    if (!event) {
        return false;
    }

    if (!overlaysAllowed()) {
        return false;
    }

    // Suppress auto-repeat key events for the pending key, so long-press for diacritics
    // works without accidentally triggering repeat input on the client side.
    //
    // Compare by native scan code (physical key) rather than Qt key code, because
    // the Qt key code can change if the modifier is released before the repeat fires
    // (e.g. Shift+/ produces Key_Question on press but Key_Slash on repeat).
    if (event->isAutoRepeat() && (event->nativeScanCode() == m_pendingNativeScanCode || event->nativeScanCode() == m_repeatNativeScanCode)) {
        // qCDebug(PlasmaKeyboard) << "Suppressing repeat press of pending overlay key" << m_pendingText;
        return true;
    }

    const bool composing = m_xkbComposeState && xkb_compose_state_get_status(m_xkbComposeState) == XKB_COMPOSE_COMPOSING;

    if (suggestionListActive()) {
        // Typing carries on while the list is open, so unlike other overlays it is not
        // cancelled by other keys; the text update that follows keeps it current.
        // Keys in the middle of a compose sequence belong to the sequence.
        if (!composing && handleSuggestionKeyPress(event)) {
            return true;
        }
    } else if (m_overlayVisible) {
        // If overlay is visible, handle Esc to cancel
        if (event->key() == Qt::Key_Escape) {
            qCDebug(PlasmaKeyboard) << "Esc pressed while overlay open; cancelling";
            cancelOverlay();
            return true;
        }

        // Handle number keys 1-9 for candidate selection
        if (event->key() >= Qt::Key_1 && event->key() <= Qt::Key_9) {
            int index = event->key() - Qt::Key_1;
            if (index < m_candidateModel->rowCount()) {
                qCDebug(PlasmaKeyboard) << "Number key" << (index + 1) << "pressed; committing candidate" << index;
                commitCandidate(index);
                return true;
            }
            // Number beyond available candidates - fall through to cancel
        }

        // Handle arrow/Enter keys for overlay navigation
        switch (event->key()) {
        case Qt::Key_Left:
        case Qt::Key_Right:
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_Return:
            // qCDebug(PlasmaKeyboard) << "Navigation key" << event->key() << "pressed while overlay open; forwarding to overlay";
            Q_EMIT overlayNavigationKeyPressed(event->key());
            return true;
        }

        // Any other key cancels the overlay
        cancelOverlay();
        // Fall through to process the new key
    }

    // The key closed the Suggestion list and is still held. Its release will be withheld, so a
    // forwarded repeat would leave the key stuck: the compositor would take it as still pressed
    // and drop the next real press. An open list handles repeats above, to move the selection.
    if (event->isAutoRepeat() && m_consumedKeyReleases.contains(event->nativeScanCode())) {
        return true;
    }

    // XKB compose state machine — handles Multi_key sequences and dead keys.
    // Keys that are part of a sequence are consumed here; the composed result
    // is committed via commit_string so it never reaches the trigger pipeline.
    if (m_xkbComposeState) {
        const xkb_keysym_t keysym = static_cast<xkb_keysym_t>(event->nativeVirtualKey());
        if (keysym != XKB_KEY_NoSymbol) {
            const xkb_compose_feed_result feedResult = xkb_compose_state_feed(m_xkbComposeState, keysym);
            if (feedResult == XKB_COMPOSE_FEED_ACCEPTED) {
                const xkb_compose_status status = xkb_compose_state_get_status(m_xkbComposeState);
                switch (status) {
                case XKB_COMPOSE_COMPOSING:
                    // Sequence started or continuing — cancel any pending overlay
                    // (it belongs to a key typed before the sequence began). The Suggestion list
                    // stays, since the composed character may be the next one of a Trigger.
                    if (m_holdTimer.isActive() || (m_overlayVisible && !suggestionListActive())) {
                        cancelOverlay();
                    }
                    return true; // Consume; do not forward to compositor.
                case XKB_COMPOSE_COMPOSED: {
                    if (m_holdTimer.isActive() || (m_overlayVisible && !suggestionListActive())) {
                        cancelOverlay();
                    }
                    char buf[64] = {};
                    if (xkb_compose_state_get_utf8(m_xkbComposeState, buf, sizeof(buf)) > 0 && m_inputPlugin) {
                        ++m_pendingSurroundingTextUpdates;
                        m_surroundingTextSettleTimer.start();
                        m_inputPlugin->commit(QString::fromUtf8(buf));
                    }
                    xkb_compose_state_reset(m_xkbComposeState);
                    return true; // Consume the completing key.
                }
                case XKB_COMPOSE_CANCELLED:
                    xkb_compose_state_reset(m_xkbComposeState);
                    break; // Fall through — process cancelling key normally.
                case XKB_COMPOSE_NOTHING:
                    break; // Not in a sequence; fall through.
                }
            } else {
                // qCDebug(PlasmaKeyboard) << "XKB compose feed result:" << feedResult << "(keysym" << keysym << "not part of a compose sequence)";
            }
            // XKB_COMPOSE_FEED_IGNORED or post-cancel: fall through to triggers.
        }
    }

    // Dispatch to triggers in order
    for (auto *trigger : m_triggers) {
        if (!trigger->isEnabled()) {
            continue;
        }

        auto result = trigger->processEvent(OverlayInputEvent::KeyPress, event, event->text(), this);
        if (result.action != OverlayAction::None || result.consumeEvent) {
            executeAction(result, trigger);
            return result.consumeEvent;
        }
    }

    return false;
}

bool OverlayController::processKeyRelease(QKeyEvent *event)
{
    if (!event) {
        return false;
    }

    // The press of this key was consumed for the Suggestion list, so the client never saw it.
    if (!event->isAutoRepeat() && m_consumedKeyReleases.remove(event->nativeScanCode())) {
        return true;
    }

    // Compare by native scan code (physical key) so that modifier changes
    // between press and release don't prevent the match.
    bool keyMatchesPending = (event->nativeScanCode() == m_pendingNativeScanCode);

    // If the overlay grace timer is running and the held key is released,
    // stop the grace timer — the overlay stays visible waiting for selection
    // or cancellation via the normal pathways.
    if (m_overlayGraceTimer.isActive() && keyMatchesPending) {
        // qCDebug(PlasmaKeyboard) << "Overlay grace timer stopped due to release of held key" << m_pendingNativeScanCode;
        m_overlayGraceTimer.stop();
    }

    bool keyRepeatActive = (m_repeatNativeScanCode != 0 && event->nativeScanCode() == m_repeatNativeScanCode);
    if (keyRepeatActive) {
        // If key repeat is active, it means we sent a synthetic key(Pressed) to the
        // client after the grace timer expired so that the client would do auto-repeat.
        //
        // Now that the physical key is released, we will simply not handle the release
        // event, so it gets forwarded and the client sees the release and stops repeating.
        // qCDebug(PlasmaKeyboard) << "Stopping repeat for" << m_repeatNativeScanCode;
        resetState();
        return false;
    }

    // Swallow release of a discarded/committed pending key.
    if (m_swallowNextRelease && event->nativeScanCode() == m_ignoreReleaseNativeScanCode) {
        if (!event->isAutoRepeat()) {
            // qCDebug(PlasmaKeyboard) << "Swallowing release for discarded overlay key" << m_ignoreReleaseNativeScanCode;
            m_swallowNextRelease = false;
            m_ignoreReleaseNativeScanCode = 0;
        }
        return true;
    }

    // Handle pending key release.
    if (!m_pendingText.isEmpty() && keyMatchesPending) {
        // Stop timer if still active
        if (m_holdTimer.isActive()) {
            m_holdTimer.stop();
        }

        if (suggestionListActive()) {
            // The list outlives the key that opened it, so forget only the key. Leaving it
            // pending would make the next key look like a rollover and swallow its release.
            m_pendingText.clear();
            m_pendingNativeScanCode = 0;
            m_pendingKeyReleased = false;
            m_pendingTrigger = nullptr;
            m_pendingSurroundingTextUpdates = 0;
            Q_EMIT pendingTextChanged();
            return true;
        }

        if (m_overlayVisible) {
            // Release doesn't close overlay; wait for selection or cancel
            m_pendingKeyReleased = true;
            return true;
        }

        // The client was already sent a synthetic key press and release, so we just need
        // to clear pending state and consume the release (which would be extra as far as the client is concerned).
        qCDebug(PlasmaKeyboard) << "Releasing before overlay; key released";
        resetState();
        return true;
    }

    // Dispatch to triggers for release handling
    for (auto *trigger : m_triggers) {
        if (!trigger->isEnabled()) {
            continue;
        }

        auto result = trigger->processEvent(OverlayInputEvent::KeyRelease, event, event->text(), this);
        if (result.action != OverlayAction::None || result.consumeEvent) {
            executeAction(result, trigger);
            return result.consumeEvent;
        }
    }

    return false;
}

bool OverlayController::processPreeditChanged(const QString &preedit)
{
    for (auto *trigger : m_triggers) {
        if (!trigger->isEnabled()) {
            continue;
        }

        auto result = trigger->processEvent(OverlayInputEvent::PreeditChanged, nullptr, preedit, this);
        if (result.action != OverlayAction::None) {
            executeAction(result, trigger);
            return true;
        }
    }
    return false;
}

bool OverlayController::processTextBeforeCursorChanged(const QString &text)
{
    for (auto *trigger : m_triggers) {
        if (!trigger->isEnabled()) {
            continue;
        }

        auto result = trigger->processEvent(OverlayInputEvent::TextBeforeCursorChanged, nullptr, text, this);
        if (result.action != OverlayAction::None) {
            executeAction(result, trigger);
            return true;
        }
    }
    return false;
}

bool OverlayController::overlayVisible() const
{
    return m_overlayVisible;
}

QString OverlayController::activeTriggerId() const
{
    return m_activeTriggerId;
}

QString OverlayController::pendingText() const
{
    return m_pendingText;
}

CandidateModel *OverlayController::candidateModel() const
{
    return m_candidateModel;
}

quint32 OverlayController::pendingNativeScanCode() const
{
    return m_pendingNativeScanCode;
}

InputPlugin *OverlayController::inputPlugin() const
{
    return m_inputPlugin;
}

void OverlayController::commitCandidate(int index)
{
    if (suggestionListActive()) {
        acceptSuggestion(index);
        return;
    }

    const QString text = m_candidateModel->insertTextAt(index);
    if (text.isEmpty()) {
        return;
    }
    commitText(text);
}

void OverlayController::commitText(const QString &text)
{
    if (text.isEmpty()) {
        return;
    }

    qCDebug(PlasmaKeyboard) << "Committing overlay selection:" << text;

    if (m_inputPlugin) {
        // The base character (m_pendingText) is still present in the text field —
        // it was committed on key-press and never retracted. Delete it now and
        // replace it with the selected candidate in one atomic operation:
        //   delete_surrounding_text is deferred by the compositor until the
        //   following commit_string, so sending both requests back-to-back
        //   guarantees they are applied together at the current cursor position.
        if (!m_pendingText.isEmpty()) {
            const int charCount = m_pendingText.length();
            m_inputPlugin->deleteSurroundingText(-charCount, charCount);
        }
        m_inputPlugin->commit(text);
    }

    setOverlayVisible(false);

    // Only swallow the next release if the key is still physically held
    if (!m_pendingKeyReleased) {
        m_ignoreReleaseNativeScanCode = m_pendingNativeScanCode;
        m_swallowNextRelease = true;
    }

    resetState();
}

void OverlayController::cancelOverlay()
{
    // The base character was committed on key-press and is already present in
    // the text field. It was never retracted, so there is nothing to restore
    // regardless of whether the overlay was visible or only the hold timer was
    // running. Simply close the overlay and reset state.

    setOverlayVisible(false);

    if (!m_pendingText.isEmpty() && !m_pendingKeyReleased) {
        m_ignoreReleaseNativeScanCode = m_pendingNativeScanCode;
        m_swallowNextRelease = true;
    }

    // Reset all triggers
    for (auto *trigger : m_triggers) {
        trigger->reset();
    }

    resetState();
}

void OverlayController::handleSurroundingTextChanged()
{
    // Typed text reaches us only as a surrounding-text update; cursor is a UTF-8 byte offset.
    //
    // Only an edit that appends or removes one character at the cursor counts, so moving the
    // cursor or pasting never triggers text expansion. Backspace only refreshes the Suggestion
    // list: it must never expand a Trigger the user just backspaced into.
    QString beforeCursor;
    bool typedForward = false;
    bool backspaced = false;
    bool beforeCursorUnchanged = false;
    if (m_inputPlugin) {
        const QString surrounding = m_inputPlugin->surroundingText();
        beforeCursor = textBeforeCursor();
        if (surrounding != m_lastSurroundingText) {
            m_lastTextChange.start();
        }
        // Some clients send the text and the cursor in separate updates, so allow a recent text change.
        const bool textChangedRecently = m_lastTextChange.isValid() && m_lastTextChange.elapsed() < 100;
        // qCDebug(PlasmaKeyboard) << "Surrounding text update:" << beforeCursor << "previous:" << m_lastBeforeCursor << "baseline:" << m_haveTextBaseline
        //                         << "recent change:" << textChangedRecently;

        // A Replacement echoes back as a surrounding-text update; that is never typing, or one that
        // looks like a longer Trigger would expand again. Do not use the settle timer for this: it
        // also runs for keys we forward on the user's behalf, and those are typing.
        const bool echo = m_replacementEchoTimer.isActive();
        const bool collapsed = m_inputPlugin->cursorPos() == m_inputPlugin->anchorPos();
        beforeCursorUnchanged = m_haveTextBaseline && collapsed && beforeCursor == m_lastBeforeCursor;
        const bool plausibleEdit = overlaysAllowed() && m_haveTextBaseline && textChangedRecently && collapsed && !echo;

        // A single added or removed character rules out the initial text load on focus change and pastes.
        // One character may be two UTF-16 units, as with an emoji.
        if (plausibleEdit && beforeCursor.startsWith(m_lastBeforeCursor)) {
            typedForward = QStringView(beforeCursor).mid(m_lastBeforeCursor.size()).toUcs4().size() == 1;
        } else if (plausibleEdit && m_lastBeforeCursor.startsWith(beforeCursor)) {
            backspaced = QStringView(m_lastBeforeCursor).mid(beforeCursor.size()).toUcs4().size() == 1;
        }

        // Starting a new word ends an Escape on the previous one.
        if (beforeCursor.isEmpty() || beforeCursor.back().isSpace()) {
            m_suggestionsSuppressed = false;
        }

        m_lastSurroundingText = surrounding;
        m_lastBeforeCursor = beforeCursor;
        m_haveTextBaseline = true;
    }

    // Typing a forwarded key also produces a credited echo, so expand before the echo-suppression below.
    if (typedForward && processTextBeforeCursorChanged(beforeCursor)) {
        // Use up the credit, or the next real edit would be mistaken for this echo.
        if (m_pendingSurroundingTextUpdates > 0) {
            --m_pendingSurroundingTextUpdates;
        }
        return;
    }

    if (backspaced && m_textExpansion && m_pendingSurroundingTextUpdates == 0) {
        const QString prefix = m_textExpansion->typedPrefix(beforeCursor);
        if (prefix.isEmpty()) {
            closeSuggestionList();
        } else {
            openSuggestionList(m_textExpansion, prefix);
        }
        return;
    }

    // If we are expecting a surrounding-text update from one of our own
    // commit/delete-surrounding-text operations, consume that credit and return.
    if (m_pendingSurroundingTextUpdates > 0) {
        qCDebug(PlasmaKeyboard) << "Ignoring self-caused surrounding-text update (" << m_pendingSurroundingTextUpdates << " remaining)";
        --m_pendingSurroundingTextUpdates;
        return;
    }

    // Counter exhausted — fall back to the settle timer.
    //
    // Some client apps (Firefox, Chromium, VS Code, …) send two or more
    // surrounding_text events for a single commit_string. The credit counter
    // above covers the first echo; the settle timer absorbs any remaining
    // echoes without a cursor-position comparison (which is unreliable when
    // the client reports a shifted surrounding-text window after insertion).
    if (m_surroundingTextSettleTimer.isActive()) {
        // qCDebug(PlasmaKeyboard) << "Ignoring extra surrounding-text echo (within settle window)";
        return;
    }

    // Clients may repeat an update, or send the text before the cursor that goes with it. The
    // Suggestions and an Escape still apply while the text before the cursor is the same.
    if (beforeCursorUnchanged && (suggestionListActive() || m_suggestionsSuppressed)) {
        return;
    }

    // Anything else is the cursor or text changing under us: the Suggestions no longer
    // describe what is before the cursor, and an Escape no longer applies unless the user is
    // still typing the same word.
    if (!typedForward) {
        m_suggestionsSuppressed = false;
    }
    if (suggestionListActive()) {
        closeSuggestionList();
    }

    // An external event changed the cursor (e.g. user tapped elsewhere in the
    // text field). Cancel any pending overlay state.
    if (m_holdTimer.isActive() || m_overlayVisible) {
        qCDebug(PlasmaKeyboard) << "External cursor move detected while overlay active; cancelling overlay";
        cancelOverlay();
        return;
    }
}

QString OverlayController::textBeforeCursor() const
{
    if (!m_inputPlugin) {
        return {};
    }
    return QString::fromUtf8(m_inputPlugin->surroundingText().toUtf8().left(m_inputPlugin->cursorPos()));
}

void OverlayController::resetTextTracking()
{
    m_haveTextBaseline = false;
    m_lastTextChange.invalidate();
    m_lastSurroundingText.clear();
    m_lastBeforeCursor.clear();
    m_suggestionsSuppressed = false;
    m_consumedKeyReleases.clear();
    // Only leaving the text field abandons a compose sequence; closing an overlay must not,
    // since starting a sequence is itself what closes one.
    if (m_xkbComposeState) {
        xkb_compose_state_reset(m_xkbComposeState);
    }
}

void OverlayController::openOverlay(const QString &triggerId, const QString &baseText, const QStringList &candidates)
{
    if (candidates.isEmpty()) {
        // No candidates: the base character was already committed on key-press
        // and is present in the text field, so no further commit is needed.
        // Simply reset state and leave the text as-is.
        resetState();
        return;
    }

    // This overlay replaces any Suggestion list that was showing.
    m_suggestionPrefix.clear();
    m_suggestionBeforeCursor.clear();
    setSelectedSuggestion(-1);

    m_activeTriggerId = triggerId;
    m_pendingText = baseText;

    m_candidateModel->setTriggerId(triggerId);
    m_candidateModel->setCandidates(candidates);

    setOverlayVisible(true);

    Q_EMIT activeTriggerIdChanged();
    Q_EMIT pendingTextChanged();
    Q_EMIT overlayRequested(triggerId, baseText);

    // Start grace timer for diacritics long-press overlays: if the user keeps
    // holding the key after the overlay opens, after a grace period the overlay
    // closes and the base character starts auto-repeating.
    //
    // Only start if there is a physically held pending key (not for emoji/text-
    // expansion overlays which don't use the hold timer pathway).
    if (!m_pendingText.isEmpty() && m_pendingTrigger && !m_pendingKeyReleased) {
        m_overlayGraceTimer.start(1000); // 1000 ms grace period after overlay opens
    }
}

void OverlayController::handleTimerExpired()
{
    if (m_pendingText.isEmpty() || !m_pendingTrigger) {
        return;
    }

    auto result = m_pendingTrigger->processEvent(OverlayInputEvent::TimerExpired, nullptr, m_pendingText, this);

    // If opening the overlay, the base character that was committed on key-press
    // is intentionally left in the text field. It will be replaced atomically
    // (delete + commit_string) when the user selects a candidate in commitText().
    // Do NOT call deleteSurroundingText here: delete_surrounding_text is deferred
    // by the compositor until the next commit_string, so a standalone delete
    // without a following commit would be consumed by a future unrelated commit
    // at a potentially different cursor position, corrupting the text.
    executeAction(result, m_pendingTrigger);
}

void OverlayController::executeAction(const OverlayTriggerResult &result, OverlayTrigger *trigger)
{
    switch (result.action) {
    case OverlayAction::OpenOverlay: {
        // Suggestions come from the typed prefix; long press uses the held key's text instead.
        if (auto *textExpansion = qobject_cast<TextExpansionTrigger *>(trigger)) {
            openSuggestionList(textExpansion, result.query);
            break;
        }
        const auto candidates = trigger->candidates(m_pendingText);
        openOverlay(trigger->triggerId(), m_pendingText, candidates);
        break;
    }
    case OverlayAction::CloseOverlay:
        if (qobject_cast<TextExpansionTrigger *>(trigger)) {
            closeSuggestionList();
        } else {
            cancelOverlay();
        }
        break;
    case OverlayAction::CommitText:
        if (!result.commitText.isEmpty()) {
            commitText(result.commitText);
        } else if (!m_pendingText.isEmpty()) {
            commitText(m_pendingText);
        }
        break;
    case OverlayAction::ReplaceText:
        // For text expansion: delete chars before cursor, then commit.
        // Both operations are sent back-to-back; delete_surrounding_text is
        // deferred by the compositor until the following commit_string, so
        // they are applied atomically. No counter increment is needed —
        // resetState() is called immediately below before the compositor's
        // surrounding_text echo can arrive, so the echo is harmless.
        if (m_inputPlugin && result.deleteBeforeCursor > 0) {
            m_inputPlugin->deleteSurroundingText(-result.deleteBeforeCursor, result.deleteBeforeCursor);
        }
        if (!result.commitText.isEmpty() && m_inputPlugin) {
            m_inputPlugin->commit(result.commitText);
        }
        resetState();
        // The replacement echoes back as a surrounding-text update; it must not count as typing.
        m_surroundingTextSettleTimer.start();
        m_replacementEchoTimer.start();
        break;
    case OverlayAction::StartTimer:
        // Flush any previous pending state to prevent character drops during
        // key rollover.
        if (!m_pendingText.isEmpty()) {
            // qCDebug(PlasmaKeyboard) << "New pending key arrived; flushing old pending state for" << m_pendingText;
            if (m_holdTimer.isActive()) {
                m_holdTimer.stop();
            }
            m_ignoreReleaseNativeScanCode = m_pendingNativeScanCode;
            m_swallowNextRelease = true;
        }

        // Set new pending state and start the hold timer
        m_pendingText = result.pendingText;
        m_pendingNativeScanCode = result.pendingNativeScanCode;
        m_pendingTrigger = trigger;
        if (result.timerDurationMs > 0) {
            // qCDebug(PlasmaKeyboard) << "Starting timer for" << m_pendingText << "duration" << result.timerDurationMs << "ms";
            m_holdTimer.start(result.timerDurationMs);
        }

        // Forward the key press to the client immediately, so the client can see the
        // key event and insert the base character into the text field without delay.
        //
        // The client will respond by inserting text and sending surrounding_text
        // back through the text-input protocol.
        //
        // Increment the echo counter and start the settle timer to prevent this
        // echo from being misidentified as an external cursor move (which would cancel the overlay).
        if (m_inputPlugin && !m_pendingText.isEmpty()) {
            // qCDebug(PlasmaKeyboard) << "Forwarding key press for" << m_pendingText;
            // The primary credit counter absorbs the first echo. The settle
            // timer absorbs any additional echoes from clients that send
            // multiple surrounding_text events per commit_string.
            ++m_pendingSurroundingTextUpdates;
            m_surroundingTextSettleTimer.start();
            m_inputPlugin->key(InputPlugin::Pressed, m_pendingNativeScanCode);
            // We need to simulate a key release to prevent the client from doing
            // auto-repeat on the key. We will swallow the next release event for this
            // key, so the client doesn't see a double release.
            m_inputPlugin->key(InputPlugin::Released, m_pendingNativeScanCode);
        }
        break;
    case OverlayAction::None:
        break;
    }
}

void OverlayController::handleOverlayGraceTimer()
{
    // If the key was already released while the overlay was visible, don't
    // start repeating — the overlay is still up waiting for selection.
    if (m_pendingKeyReleased || m_pendingText.isEmpty()) {
        return;
    }

    // qCDebug(PlasmaKeyboard) << "Overlay grace timer expired; starting repeat for" << m_pendingText;

    setOverlayVisible(false);

    // Send a synthetic key press so the client will begin key repeat.
    m_repeatNativeScanCode = m_pendingNativeScanCode;
    m_inputPlugin->key(InputPlugin::Pressed, m_repeatNativeScanCode);
    // No key release is sent here — the physical release (handled in processKeyRelease) sends
    // the final key(Released) to balance it.
}

void OverlayController::resetState()
{
    if (m_holdTimer.isActive()) {
        m_holdTimer.stop();
    }
    m_repeatNativeScanCode = 0;
    m_overlayGraceTimer.stop();

    const bool wasVisible = m_overlayVisible;
    const bool hadPending = !m_pendingText.isEmpty();
    const bool hadTrigger = !m_activeTriggerId.isEmpty();

    m_overlayVisible = false;
    m_pendingText.clear();
    m_pendingNativeScanCode = 0;
    m_pendingKeyReleased = false;
    m_activeTriggerId.clear();
    m_pendingTrigger = nullptr;
    m_candidateModel->clear();
    m_suggestionPrefix.clear();
    m_suggestionBeforeCursor.clear();
    m_pendingSurroundingTextUpdates = 0;
    m_surroundingTextSettleTimer.stop();

    if (wasVisible) {
        Q_EMIT overlayVisibleChanged();
    }
    if (hadPending) {
        Q_EMIT pendingTextChanged();
    }
    if (hadTrigger) {
        Q_EMIT activeTriggerIdChanged();
    }
}

bool OverlayController::overlaysAllowed() const
{
    // Terminals don't usually offer us surrounding_text information, so sadly we can't show
    // overlays there. See: https://invent.kde.org/plasma/plasma-keyboard/-/work_items/88
    return !m_inputPlugin || m_inputPlugin->contentPurpose() != InputPlugin::content_purpose_terminal;
}

bool OverlayController::suggestionListActive() const
{
    return m_overlayVisible && m_activeTriggerId == QLatin1String("textexpansion");
}

void OverlayController::openSuggestionList(TextExpansionTrigger *trigger, const QString &prefix)
{
    // A diacritics overlay is a deliberate action by the user; typing must not replace it.
    if (m_overlayVisible && !suggestionListActive()) {
        return;
    }

    if (m_suggestionsSuppressed) {
        closeSuggestionList();
        return;
    }

    const QList<TextExpansionTrigger::Suggestion> suggestions = trigger->suggestions(prefix);
    if (suggestions.isEmpty()) {
        closeSuggestionList();
        return;
    }

    // The model holds each Trigger with its raw Replacement; Variables are expanded only on accepting.
    QList<CandidateModel::Candidate> shown;
    const qsizetype count = std::min<qsizetype>(suggestions.size(), MaxSuggestions);
    shown.reserve(count);
    for (qsizetype i = 0; i < count; ++i) {
        shown.append({suggestions.at(i).trigger, suggestions.at(i).replacement, {}, {}, {}});
    }

    const bool triggerChanged = m_activeTriggerId != trigger->triggerId();
    m_activeTriggerId = trigger->triggerId();
    m_suggestionPrefix = prefix;
    m_suggestionBeforeCursor = m_lastBeforeCursor;

    m_candidateModel->setTriggerId(m_activeTriggerId);
    m_candidateModel->setQuery(prefix);
    m_candidateModel->setCandidates(shown, static_cast<int>(suggestions.size() - count));

    // The selection belonged to the previous rows.
    setSelectedSuggestion(-1);

    // Announced before showing, so the view never builds the previous trigger's content first.
    if (triggerChanged) {
        Q_EMIT activeTriggerIdChanged();
    }
    setOverlayVisible(true);
    Q_EMIT overlayRequested(m_activeTriggerId, prefix);
}

void OverlayController::closeSuggestionList()
{
    if (!suggestionListActive()) {
        return;
    }

    m_suggestionPrefix.clear();
    m_suggestionBeforeCursor.clear();
    m_candidateModel->clear();
    setSelectedSuggestion(-1);
    m_activeTriggerId.clear();
    setOverlayVisible(false);
    Q_EMIT activeTriggerIdChanged();

    // Forget that the trigger asked for a list, so it does not ask to close one again.
    if (m_textExpansion) {
        m_textExpansion->reset();
    }
}

int OverlayController::selectedSuggestion() const
{
    return m_selectedSuggestion;
}

void OverlayController::setSelectedSuggestion(int index)
{
    if (m_selectedSuggestion == index) {
        return;
    }
    m_selectedSuggestion = index;
    Q_EMIT selectedSuggestionChanged();
}

bool OverlayController::handleSuggestionKeyPress(const QKeyEvent *event)
{
    // Shortcuts such as Ctrl+Enter or Shift+Down (text selection) belong to the client.
    if ((event->modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier) {
        return false;
    }

    const int rows = m_candidateModel->rowCount();
    bool consumed = false;

    switch (event->key()) {
    case Qt::Key_Escape:
        // Hide the list, and keep it hidden while the user carries on with this word.
        m_suggestionsSuppressed = true;
        closeSuggestionList();
        consumed = true;
        break;
    case Qt::Key_Down:
        setSelectedSuggestion(m_selectedSuggestion < 0 ? 0 : std::min(m_selectedSuggestion + 1, rows - 1));
        consumed = true;
        break;
    case Qt::Key_Up:
        setSelectedSuggestion(m_selectedSuggestion < 0 ? rows - 1 : std::max(m_selectedSuggestion - 1, 0));
        consumed = true;
        break;
    case Qt::Key_Tab:
    case Qt::Key_Return:
    case Qt::Key_Enter:
        // With nothing selected these are ordinary keys: indent or move focus, or a new line.
        if (m_selectedSuggestion >= 0) {
            acceptSuggestion(m_selectedSuggestion);
            consumed = true;
        }
        break;
    default:
        break;
    }

    if (consumed && !event->isAutoRepeat()) {
        m_consumedKeyReleases.insert(event->nativeScanCode());
    }
    return consumed;
}

void OverlayController::acceptSuggestion(int index)
{
    if (!suggestionListActive() || index < 0 || index >= m_candidateModel->rowCount()) {
        return;
    }

    const QString trigger = m_candidateModel->data(m_candidateModel->index(index, 0), CandidateModel::DisplayRole).toString();
    const QString replacement = m_candidateModel->insertTextAt(index);
    const QString prefix = m_suggestionPrefix;

    // Never edit text on the strength of a list built for something else: the context,
    // the cursor, any selection, the text before the cursor, and the Match must all be as
    // they were when the Suggestion was offered.
    bool current = m_inputPlugin && m_inputPlugin->hasContext() && m_textExpansion;
    current = current && m_inputPlugin->cursorPos() == m_inputPlugin->anchorPos();
    current = current && !prefix.isEmpty() && textBeforeCursor() == m_suggestionBeforeCursor && m_suggestionBeforeCursor.endsWith(prefix);
    if (current) {
        const QList<TextExpansionTrigger::Suggestion> offered = m_textExpansion->suggestions(prefix);
        current = index < offered.size() && offered.at(index).trigger == trigger && offered.at(index).replacement == replacement;
    }

    closeSuggestionList();
    if (!current) {
        qCDebug(PlasmaKeyboard) << "Suggestion no longer current; not accepting it";
        return;
    }

    // delete_surrounding_text is deferred by the compositor until the following commit_string,
    // so the two are applied together. Lengths are UTF-8 bytes.
    const int bytes = prefix.toUtf8().size();
    m_inputPlugin->deleteSurroundingText(-bytes, bytes);
    m_inputPlugin->commit(TextExpansionTrigger::expandVariables(replacement));

    // The replacement echoes back as a surrounding-text update; it must not count as typing.
    m_surroundingTextSettleTimer.start();
    m_replacementEchoTimer.start();
}

void OverlayController::setOverlayVisible(bool visible)
{
    if (m_overlayVisible == visible) {
        return;
    }
    m_overlayVisible = visible;
    Q_EMIT overlayVisibleChanged();
}

#include "moc_overlaycontroller.cpp"
