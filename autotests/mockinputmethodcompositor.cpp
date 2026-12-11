// SPDX-FileCopyrightText: 2026 Aleix Pol <aleixpol@kde.org>
// SPDX-License-Identifier: GPL-2.0-or-later

#include "mockcompositortest.h"

#include <QScopeGuard>
#include <QSignalSpy>

#include <linux/input-event-codes.h>
#include <xkbcommon/xkbcommon-compose.h>

class MockInputMethodCompositorTest : public MockCompositorTest
{
    Q_OBJECT

public:
    MockInputMethodCompositorTest() = default;

private Q_SLOTS:
    void initTestCase()
    {
        startCompositor();
    }

    void cleanup()
    {
        settle();
    }

    void sendKey(int key, int interval)
    {
        auto keyboard = m_inputMethod->context()->keyboard();
        Q_ASSERT(keyboard);
        keyboard->sendKey(key, WL_KEYBOARD_KEY_STATE_PRESSED);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(interval);
        keyboard->sendKey(key, WL_KEYBOARD_KEY_STATE_RELEASED);
        wl_display_flush_clients(m_compositor->display());
    }

    /**
     * Sets an updated keymap and waits for it to be processed.
     *
     * @param layout XKB layout name (e.g. "us")
     * @param variant XKB variant name (e.g. "intl"), or nullptr for none
     */
    void setKeymap(const char *layout, const char *variant = nullptr)
    {
        auto *keyboard = m_inputMethod->context()->keyboard();
        Q_ASSERT(keyboard);
        keyboard->setKeymap(layout, variant);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(200);
    }

    /**
     * Helper that simulates a tap on the on-screen keyboard at the given position.
     *
     * Waits for the surface to have content before sending the tap, and waits briefly
     * after to allow the event to be processed.
     *
     * @param position The position to tap on the on-screen keyboard.
     */
    void tapInputPanel(const QPointF &position)
    {
        if (!m_inputPanel->surface()) {
            QSignalSpy surfaceSpy(m_inputPanel.get(), &InputPanelV1::inputPanelSurfaceCreated);
            QVERIFY(surfaceSpy.wait());
        }

        auto *surface = m_inputPanel->surface();
        QVERIFY(surface);
        QTRY_VERIFY_WITH_TIMEOUT(surface->hasContent(), 5000);

        tap(surface, position);
    }

    /**
     * Helper that returns the size of the input panel surface, or an empty size if not available.
     */
    QSize inputPanelSurfaceSize() const
    {
        auto *surface = m_inputPanel->surface();
        if (!surface) {
            return {};
        }

        const QSize destinationSize = surface->destinationSize();
        return destinationSize.isEmpty() ? surface->bufferSize() : destinationSize;
    }

    /**
     *  Test that tapping a key on the on-screen keyboard commits the expected character.
     */
    void testOnScreenKeyboardCommitsCharacter()
    {
        if (!m_inputPanel->surface()) {
            QSignalSpy surfaceSpy(m_inputPanel.get(), &InputPanelV1::inputPanelSurfaceCreated);
            QVERIFY(surfaceSpy.wait());
        }

        auto *surface = m_inputPanel->surface();
        QVERIFY(surface);
        QTRY_VERIFY_WITH_TIMEOUT(surface->hasContent(), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(!inputPanelSurfaceSize().isEmpty(), 5000);

        const QSize surfaceSize = inputPanelSurfaceSize();
        const qreal keyboardHeight = std::max(m_output->geometry().height() * 0.3, 150.0);
        constexpr int keysPerRow = 10, numberOfRows = 4;
        const qreal keyWidth = static_cast<qreal>(surfaceSize.width()) / keysPerRow;
        const QPointF qKeyCenter(keyWidth / 2, surfaceSize.height() - keyboardHeight + keyboardHeight / (numberOfRows * 2));

        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        tapInputPanel(qKeyCenter);
        QVERIFY(commitStringSpy.count() || commitStringSpy.wait());
        QCOMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("q"));
    }

    // Verify navigation consumes its keys and Escape restores forwarding
    void testKeyboardNavigationCommitsCharacter()
    {
        if (!m_inputPanel->surface()) {
            QSignalSpy surfaceSpy(m_inputPanel.get(), &InputPanelV1::inputPanelSurfaceCreated);
            QVERIFY(surfaceSpy.wait());
        }

        auto *surface = m_inputPanel->surface();
        QVERIFY(surface);
        QTRY_VERIFY_WITH_TIMEOUT(surface->hasContent(), 5000);

        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        QSignalSpy keysymSpy(m_inputMethod->context(), &InputMethodContext::keysymReceived);
        QSignalSpy keySpy(m_inputMethod->context(), &InputMethodContext::keyReceived);

        sendKey(KEY_RIGHT, 100);
        sendKey(KEY_RIGHT, 100);
        sendKey(KEY_ENTER, 100);

        QVERIFY(commitStringSpy.count() || commitStringSpy.wait());
        QCOMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("w"));

        for (const QList<QVariant> &args : keysymSpy) {
            const uint32_t sym = args.at(0).toUInt();
            QVERIFY2(sym != XKB_KEY_Right && sym != XKB_KEY_Return, "Keyboard navigation keys were incorrectly forwarded via keysym");
        }

        sendKey(KEY_ESC, 100);
        sendKey(KEY_ENTER, 100);

        QTRY_COMPARE(commitStringSpy.count(), 2);
        QCOMPARE(commitStringSpy.at(1).first().toString(), QStringLiteral("\r"));

        bool enterForwarded = false;
        for (const QList<QVariant> &args : keySpy) {
            const uint32_t key = args.at(0).toUInt();
            QVERIFY2(key != KEY_RIGHT && key != KEY_ESC, "A keyboard navigation key was incorrectly forwarded via key");
            enterForwarded = enterForwarded || key == KEY_ENTER;
        }
        QVERIFY(enterForwarded);
    }

    // Verify Right continues at the start of the next row
    void testKeyboardNavigationMovesRightToNextRow()
    {
        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);

        for (int i = 0; i < 11; ++i) {
            sendKey(KEY_RIGHT, 20);
        }
        sendKey(KEY_ENTER, 100);

        QVERIFY(commitStringSpy.count() || commitStringSpy.wait());
        QCOMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("a"));

        sendKey(KEY_ESC, 100);
    }

    // Verify reopening the keyboard resets navigation
    void testKeyboardNavigationResetsAfterReopen()
    {
        sendKey(KEY_RIGHT, 20);
        sendKey(KEY_RIGHT, 20);

        m_inputMethod->sendDeactivate();
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(100);

        m_inputMethod->sendActivate();
        wl_display_flush_clients(m_compositor->display());
        QVERIFY(m_inputMethod->context());
        if (!m_inputMethod->context()->keyboard()) {
            QSignalSpy grabSpy(m_inputMethod->context(), &InputMethodContext::keyboardGrabbed);
            QVERIFY(grabSpy.wait());
        }

        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        sendKey(KEY_RIGHT, 20);
        sendKey(KEY_ENTER, 100);

        QVERIFY(commitStringSpy.count() || commitStringSpy.wait());
        QCOMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("q"));

        sendKey(KEY_ESC, 100);
    }

    // Verify long press keeps alternate selection open
    void testKeyboardNavigationLongPressOpensAlternativeKeys()
    {
        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);

        sendKey(KEY_RIGHT, 20);
        sendKey(KEY_RIGHT, 20);
        sendKey(KEY_RIGHT, 20);
        sendKey(KEY_ENTER, 600);
        QTest::qWait(100);
        QVERIFY(commitStringSpy.isEmpty());

        sendKey(KEY_RIGHT, 100);
        sendKey(KEY_ENTER, 100);

        QVERIFY(commitStringSpy.count() || commitStringSpy.wait());
        QCOMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("ë"));

        sendKey(KEY_ESC, 100);
    }

    void testLongPressShowsOverlayPanel()
    {
        QSignalSpy overlaySpy(m_inputPanel.get(), &InputPanelV1::overlayPanelRequested);

        sendKey(KEY_A, 2000);
        QVERIFY(overlaySpy.count() || overlaySpy.wait());

        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        sendKey(KEY_1, 10);
        QVERIFY(commitStringSpy.count() || commitStringSpy.wait());
        QCOMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("á"));
    }

    /** Test that a short press of a key does not trigger the overlay panel and commits the expected character. */
    void testShortPressDoesNotShowOverlayPanel()
    {
        QSignalSpy overlaySpy(m_inputPanel.get(), &InputPanelV1::overlayPanelRequested);

        sendKey(KEY_A, 100);
        QTest::qWait(300); // give plasma-keyboard time to react
        QVERIFY(overlaySpy.isEmpty()); // now we're more confident

        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        sendKey(KEY_1, 10);
        QVERIFY(commitStringSpy.count() || commitStringSpy.wait());
        QCOMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("1"));
    }

    /** Test that multiple short key presses (e.g. typing quickly) does not trigger the overlay panel. */
    void testMultipleShortPressesDoesNotShowOverlayPanel()
    {
        QSignalSpy overlaySpy(m_inputPanel.get(), &InputPanelV1::overlayPanelRequested);
        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);

        const int interval = 50;

        // swim days
        sendKey(KEY_S, interval);
        sendKey(KEY_W, interval);
        sendKey(KEY_I, interval);
        sendKey(KEY_M, interval);
        sendKey(KEY_SPACE, interval);
        sendKey(KEY_D, interval);
        sendKey(KEY_A, interval);
        sendKey(KEY_Y, interval);
        sendKey(KEY_S, interval);

        QTest::qWait(300); // give plasma-keyboard time to react
        QVERIFY(overlaySpy.isEmpty()); // now we're more confident

        QTRY_COMPARE(commitStringSpy.count(), 9);
        QCOMPARE(commitStringSpy.at(0).first().toString(), QStringLiteral("s"));
        QCOMPARE(commitStringSpy.at(1).first().toString(), QStringLiteral("w"));
        QCOMPARE(commitStringSpy.at(2).first().toString(), QStringLiteral("i"));
        QCOMPARE(commitStringSpy.at(3).first().toString(), QStringLiteral("m"));
        QCOMPARE(commitStringSpy.at(4).first().toString(), QStringLiteral(" "));
        QCOMPARE(commitStringSpy.at(5).first().toString(), QStringLiteral("d"));
        QCOMPARE(commitStringSpy.at(6).first().toString(), QStringLiteral("a"));
        QCOMPARE(commitStringSpy.at(7).first().toString(), QStringLiteral("y"));
        QCOMPARE(commitStringSpy.at(8).first().toString(), QStringLiteral("s"));
    }

    /** Test that navigating the diacritics menu with arrow keys and pressing enter commits the correct character. */
    void testDiacriticsKeyNavigation()
    {
        QSignalSpy overlaySpy(m_inputPanel.get(), &InputPanelV1::overlayPanelRequested);

        sendKey(KEY_1, 2000);
        QVERIFY(overlaySpy.count() || overlaySpy.wait());

        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        sendKey(KEY_RIGHT, 100);
        sendKey(KEY_RIGHT, 100);
        sendKey(KEY_ENTER, 100);
        QVERIFY(commitStringSpy.count() || commitStringSpy.wait());
        QCOMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("½"));
    }

    /** Test that the diacritics ordering follows the locale of the physical keyboard layout. */
    void testDiacriticsUseKeymapLocale()
    {
        // German layout: "a" should offer "ä" first rather than the base ordering's "á"
        setKeymap("de");
        auto restoreKeymap = qScopeGuard([this] {
            setKeymap("us");
        });

        QSignalSpy overlaySpy(m_inputPanel.get(), &InputPanelV1::overlayPanelRequested);
        sendKey(KEY_A, 2000);
        QVERIFY(overlaySpy.count() || overlaySpy.wait());

        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        sendKey(KEY_1, 10);
        QVERIFY(commitStringSpy.count() || commitStringSpy.wait());
        QCOMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("ä"));
    }

    /**
     * Test that a Multi_key compose sequence (Multi_key + t + m → ™) is handled
     * locally by the XKB compose state machine in OverlayController. The
     * intermediate keys must be consumed and not forwarded to the compositor;
     * only the composed result should arrive via commit_string.
     */
    void testComposeSequence()
    {
        // Skip if no XKB compose table is available for the current locale.
        // Without one, OverlayController::m_xkbComposeState is null and the
        // compose sequence would not be processed locally.
        {
            QXkbCommon::ScopedXKBContext xkbContext(xkb_context_new(XKB_CONTEXT_NO_FLAGS));
            if (!xkbContext) {
                QSKIP("Could not create XKB context");
            }
            const char *locale = setlocale(LC_CTYPE, nullptr);
            if (!locale || locale[0] == '\0') {
                locale = "C";
            }
            xkb_compose_table *composeTable = xkb_compose_table_new_from_locale(xkbContext.get(), locale, XKB_COMPOSE_COMPILE_NO_FLAGS);
            if (!composeTable) {
                QSKIP("No XKB compose table available for the current locale");
            }
            xkb_compose_table_unref(composeTable);
        }

        QSignalSpy overlaySpy(m_inputPanel.get(), &InputPanelV1::overlayPanelRequested);
        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        QSignalSpy keysymSpy(m_inputMethod->context(), &InputMethodContext::keysymReceived);

        // Send the compose sequence: Multi_key → t → m → ™
        // KEY_COMPOSE (127) maps to Multi_key via the compose:menu keymap option.
        sendKey(KEY_COMPOSE, 10);
        sendKey(KEY_T, 10);
        sendKey(KEY_M, 10);

        // Exactly one commit_string with the composed character should arrive.
        QTRY_COMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("™"));

        // The intermediate keys (t, m) must not have been forwarded via keysym.
        // XKB_KEY_t = 0x74, XKB_KEY_m = 0x6d
        for (const QList<QVariant> &args : keysymSpy) {
            const uint32_t sym = args.at(0).toUInt();
            QVERIFY2(sym != 0x74 && sym != 0x6d, "A compose sequence key (t or m) was incorrectly forwarded via keysym");
        }

        // No overlay should have appeared during the compose sequence.
        QTest::qWait(200);
        QVERIFY(overlaySpy.isEmpty());
    }

    /**
     * Test that pressing a dead key (e.g. the grave key `) followed by a character key (e.g. a) results
     * in the correct composed character (e.g. à) being committed, without the dead key
     * being forwarded as a separate keysym or commit_string.
     */
    void testDeadKeySequence()
    {
        // Switch to the US intl with dead keys layout for the test.
        setKeymap("us", "intl");

        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        QSignalSpy keysymSpy(m_inputMethod->context(), &InputMethodContext::keysymReceived);

        // Send the dead key sequence: ` → a = à
        sendKey(KEY_GRAVE, 10);
        sendKey(KEY_A, 10);

        // Exactly one commit_string with the composed character should arrive.
        QTRY_COMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), QStringLiteral("à"));

        // The dead key (`) must not have been forwarded via keysym.
        // XKB_KEY_grave = 0x60
        for (const QList<QVariant> &args : keysymSpy) {
            const uint32_t sym = args.at(0).toUInt();
            QVERIFY2(sym != 0x60, "The dead key (`) was incorrectly forwarded via keysym");
        }

        // Set the keymap back to the default to avoid affecting other tests.
        setKeymap("us", nullptr);
    }

    /**
     * Verify holding down spacebar triggers auto-repeat, and results in multiple
     * commit_string signals with " ".
     */
    void testSpacebarRepeatWorks()
    {
        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);

        // Press and hold spacebar to trigger auto-repeat
        sendKeyWithRepeat(KEY_SPACE);

        // We should have received multiple commit_string signals with " "
        QTRY_VERIFY(commitStringSpy.count() > 1);
        for (const QList<QVariant> &args : commitStringSpy) {
            QCOMPARE(args.first().toString(), QStringLiteral(" "));
        }
    }

    /**
     * Test that normal key press/releases of printable keys forwards the key events via
     * key() and not via commit_string. Non-diacritic keys should fall through to normal
     * forwarding in Keyboard::keyboard_key(), preserving compositor-side auto-repeat.
     */
    void testKeysForwardedViaKey()
    {
        QSignalSpy keySpy(m_inputMethod->context(), &InputMethodContext::keyReceived);

        // A key without diacritics options.
        sendKey(KEY_Z, 10);

        // The key should be forwarded via key() for both press and release.
        // Use the LAST two events to avoid capturing any stale events from a
        // previous test.
        QTRY_VERIFY(keySpy.count() >= 2);
        int last = keySpy.count() - 1;
        int secondLast = last - 1;

        QCOMPARE(keySpy.at(secondLast).at(0).toUInt(), static_cast<uint32_t>(KEY_Z));
        QCOMPARE(keySpy.at(secondLast).at(1).toUInt(), static_cast<uint32_t>(WL_KEYBOARD_KEY_STATE_PRESSED));
        QCOMPARE(keySpy.at(last).at(0).toUInt(), static_cast<uint32_t>(KEY_Z));
        QCOMPARE(keySpy.at(last).at(1).toUInt(), static_cast<uint32_t>(WL_KEYBOARD_KEY_STATE_RELEASED));

        // A key with diacritics options.
        sendKey(KEY_A, 10);

        QTRY_VERIFY(keySpy.count() >= 4);
        last = keySpy.count() - 1;
        secondLast = last - 1;

        QCOMPARE(keySpy.at(secondLast).at(0).toUInt(), static_cast<uint32_t>(KEY_A));
        QCOMPARE(keySpy.at(secondLast).at(1).toUInt(), static_cast<uint32_t>(WL_KEYBOARD_KEY_STATE_PRESSED));
        QCOMPARE(keySpy.at(last).at(0).toUInt(), static_cast<uint32_t>(KEY_A));
        QCOMPARE(keySpy.at(last).at(1).toUInt(), static_cast<uint32_t>(WL_KEYBOARD_KEY_STATE_RELEASED));
    }

    void cleanupTestCase()
    {
        stopCompositor();
    }

private:
    /**
     * Helper that simulates compositor-side auto-repeat when a key is held.
     *
     * Sends a press event, waits for the initial repeat delay, then sends multiple
     * additional press events at the repeat interval to simulate compositor-side
     * key repeat, and finally sends the release event.
     *
     * Unlike sendKey() which produces a single press/release tap, this helper
     * generates the sequence of events that a real compositor sends during
     * auto-repeat, testing the repeat pipeline end-to-end.
     *
     * @param key The Linux scancode of the key (KEY_* from input-event-codes.h)
     * @param repeatDelayMs Initial delay before repeat begins
     * @param repeatIntervalMs Interval between repeat events
     * @param repeatCount Number of repeat events to send
     */
    void sendKeyWithRepeat(int key, int repeatDelayMs = 300, int repeatIntervalMs = 50, int repeatCount = 5)
    {
        auto keyboard = m_inputMethod->context()->keyboard();
        Q_ASSERT(keyboard);

        // First press
        keyboard->sendKey(key, WL_KEYBOARD_KEY_STATE_PRESSED);
        wl_display_flush_clients(m_compositor->display());

        // Wait for the initial repeat delay
        QTest::qWait(repeatDelayMs);

        // Send repeat events at the repeat interval using the dedicated
        // WL_KEYBOARD_KEY_STATE_REPEATED state, which informs the client that these are
        // auto-repeat presses rather than independent key-down events.
        for (int i = 0; i < repeatCount; ++i) {
            keyboard->sendKey(key, WL_KEYBOARD_KEY_STATE_REPEATED);
            wl_display_flush_clients(m_compositor->display());
            QTest::qWait(repeatIntervalMs);
        }

        keyboard->sendKey(key, WL_KEYBOARD_KEY_STATE_RELEASED);
        wl_display_flush_clients(m_compositor->display());
    }
};

QTEST_MAIN(MockInputMethodCompositorTest)

#include "mockinputmethodcompositor.moc"
