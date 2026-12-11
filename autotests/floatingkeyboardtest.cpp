// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

#include "mockcompositortest.h"

#include <QSignalSpy>

using namespace Qt::StringLiterals;

static constexpr QSize SCREEN_SIZE(1280, 720);

// Sizes of the panel's parts
static constexpr int HANDLE_HEIGHT = 18;
static constexpr int PADDING = 8;
static constexpr QMargins RESIZE_MARGINS(PADDING, PADDING, PADDING, PADDING);

// Rounding and antialiasing can slightly move the visible edges of the panel
static constexpr int TOLERANCE = 2;
static constexpr QMargins TOLERANCE_MARGINS(TOLERANCE, TOLERANCE, TOLERANCE, TOLERANCE);

static bool fuzzyCompare(const QRect &a, const QRect &b)
{
    return a.marginsAdded(TOLERANCE_MARGINS).contains(b) && b.marginsAdded(TOLERANCE_MARGINS).contains(a);
}

// Tests the floating mode of the keyboard, in which the panel is in a fullscreen layer-shell window
class FloatingKeyboardTest : public MockCompositorTest
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        startCompositor();
        if (QTest::currentTestFailed()) {
            return;
        }
        if (!hasPrivateDBus()) {
            QSKIP("Floating needs a private session bus, but dbus-daemon could not be started");
        }

        QTRY_VERIFY(dockedSurface() && dockedSurface()->hasContent());
        m_dockedSize = dockedSurface()->bufferSize();
        QCOMPARE(m_dockedSize.width(), SCREEN_SIZE.width());
    }

    // Each test starts with a floating keyboard on an unlocked screen
    void init()
    {
        setFloating(true);
        verifyFloating();
    }

    void cleanup()
    {
        m_kwinVirtualKeyboard.setVisible(true);
        m_screenSaver.setActive(false);
        setScreenSaverAvailable(true);
        settle();
    }

    void cleanupTestCase()
    {
        stopCompositor();
    }

    // The window covers the whole screen, so it would block all input if its input region was wrong
    void testToggleFloating()
    {
        verifyInputRegion();

        setFloating(false);
        verifyDocked();

        setFloating(true);
        verifyFloating();
        verifyInputRegion();
        verifyTyping();
    }

    void testMove()
    {
        const QRect before = panelRect();
        const QPoint offset(-60, -120);

        drag(handleCenter(), handleCenter() + offset);

        QTRY_VERIFY(fuzzyCompare(panelRect(), before.translated(offset)));
        verifyInputRegion();
    }

    void testResize_data()
    {
        QTest::addColumn<bool>("topLeft");
        QTest::newRow("grow from top left") << true;
        QTest::newRow("shrink from bottom right") << false;
    }

    // Verify the panel doesn't jump when the resize preview is replaced with the real size
    void testResize()
    {
        QFETCH(bool, topLeft);

        const QRect before = panelRect();
        const QPoint start = topLeft ? before.topLeft() : before.bottomRight();
        const QPoint end = start - QPoint(50, 40);

        dragWithoutRelease(start, end);
        QTRY_VERIFY(panelRect().size() != before.size());
        settle();
        const QRect preview = panelRect();
        QVERIFY(!inputRegionMatchesPanel());

        // The input region isn't updated for the preview, so once it matches the real size is shown
        touchRelease(floatingSurface(), end);
        verifyInputRegion();
        QVERIFY(fuzzyCompare(panelRect(), preview));
    }

    void testHidesWithVirtualKeyboard()
    {
        m_kwinVirtualKeyboard.setVisible(false);
        QTRY_VERIFY(!floatingSurface());

        m_kwinVirtualKeyboard.setVisible(true);
        verifyFloating();
    }

    // The floating window can't be shown on the lock screen, so the password couldn't be typed
    void testDocksWhileScreenMayBeLocked()
    {
        m_screenSaver.setActive(true);
        verifyDocked();
        verifyTyping();

        m_screenSaver.setActive(false);
        verifyFloating();

        // Without the service we can't know whether the screen is locked
        setScreenSaverAvailable(false);
        verifyDocked();

        setScreenSaverAvailable(true);
        verifyFloating();
    }

    // Verify the preedit bubble is below the panel if there is no space for it above
    void testPreeditBubbleStaysOnScreen()
    {
#ifndef HAVE_PINYIN_LAYOUT
        QSKIP("Needs the pinyin layout to have preedit text");
#endif
        changeSetting(u"enabledKeyboardLayoutIds"_s, u"org.kde.plasma.keyboard.zh_CN/pinyin"_s);
        QTest::qWait(500); // give plasma-keyboard time to load the layout

        drag(handleCenter(), QPointF(handleCenter().x(), 0));
        QTRY_VERIFY(panelRect().top() <= TOLERANCE);
        settle();

        const QRect panel = panelRect();
        tap(floatingSurface(), floatingKeyCenter());
        QTRY_VERIFY(panelRect().bottom() > panel.bottom() + TOLERANCE);
    }

private:
    QWaylandSurface *dockedSurface() const
    {
        return m_inputPanel->toplevelSurface();
    }

    QWaylandSurface *floatingSurface() const
    {
        auto *layerSurface = m_layerShell->layerSurface();
        return layerSurface ? layerSurface->surface() : nullptr;
    }

    // The opaque part of the floating window, which doesn't include shadows
    QRect panelRect() const
    {
        if (!floatingSurface()) {
            return {};
        }

        const QImage image = m_layerShell->layerSurface()->image().convertToFormat(QImage::Format_ARGB32);
        QRect rect;
        for (int y = 0; y < image.height(); ++y) {
            const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                if (qAlpha(line[x]) == 255) {
                    rect |= QRect(x, y, 1, 1);
                }
            }
        }
        return rect;
    }

    QPointF handleCenter() const
    {
        const QRect panel = panelRect();
        return QPointF(panel.center().x(), panel.top() + HANDLE_HEIGHT / 2);
    }

    // Center of the "q" key, which is the first of 10 keys in the first of 4 rows
    QPointF floatingKeyCenter() const
    {
        const QRect panel = panelRect();
        const qreal keysHeight = (panel.height() - HANDLE_HEIGHT - PADDING * 2) * 0.86; // the rest is the strip
        return QPointF(panel.left() + PADDING + panel.width() / 20, panel.bottom() - PADDING - keysHeight * 7 / 8);
    }

    QPointF dockedKeyCenter() const
    {
        const qreal keysHeight = SCREEN_SIZE.height() * 0.3;
        return QPointF(SCREEN_SIZE.width() / 20, m_dockedSize.height() - keysHeight * 7 / 8);
    }

    bool inputRegionMatchesPanel() const
    {
        const QRect expected = panelRect().marginsAdded(RESIZE_MARGINS);
        const QRect inner = expected.marginsRemoved(TOLERANCE_MARGINS);
        const QRect outer = expected.marginsAdded(TOLERANCE_MARGINS);

        for (int y = 0; y < SCREEN_SIZE.height(); y += 3) {
            for (int x = 0; x < SCREEN_SIZE.width(); x += 3) {
                const QPoint point(x, y);
                const bool hasInput = floatingSurface()->inputRegionContains(point);
                if ((hasInput && !outer.contains(point)) || (!hasInput && inner.contains(point))) {
                    return false;
                }
            }
        }
        return true;
    }

    void setFloating(bool floating)
    {
        changeSetting(u"panelFloating"_s, floating);
    }

    void drag(const QPointF &from, const QPointF &to)
    {
        dragWithoutRelease(from, to);
        touchRelease(floatingSurface(), to);
    }

    void dragWithoutRelease(const QPointF &from, const QPointF &to)
    {
        constexpr int steps = 10;
        touchPress(floatingSurface(), from);
        for (int i = 1; i <= steps; ++i) {
            QTest::qWait(10);
            touchMove(floatingSurface(), from + (to - from) * i / steps);
        }
        QTest::qWait(10);
    }

    void verifyFloating()
    {
        QTRY_VERIFY(panelRect().isValid());
        QTRY_COMPARE(dockedSurface()->bufferSize(), QSize(1, 1));
    }

    void verifyDocked()
    {
        QTRY_VERIFY(!floatingSurface());
        QTRY_COMPARE(dockedSurface()->bufferSize(), m_dockedSize);
    }

    void verifyInputRegion()
    {
        QTRY_VERIFY(inputRegionMatchesPanel());
    }

    void verifyTyping()
    {
        QSignalSpy commitStringSpy(m_inputMethod->context(), &InputMethodContext::commitStringChanged);
        if (floatingSurface()) {
            tap(floatingSurface(), floatingKeyCenter());
        } else {
            tap(dockedSurface(), dockedKeyCenter());
        }
        QTRY_COMPARE(commitStringSpy.count(), 1);
        QCOMPARE(commitStringSpy.first().first().toString(), u"q"_s);
    }

    QSize m_dockedSize;
};

QTEST_MAIN(FloatingKeyboardTest)

#include "floatingkeyboardtest.moc"
