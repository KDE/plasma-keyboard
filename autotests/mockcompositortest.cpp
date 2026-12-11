// SPDX-FileCopyrightText: 2026 Aleix Pol <aleixpol@kde.org>
// SPDX-License-Identifier: GPL-2.0-or-later

#include "mockcompositortest.h"

#include <KConfig>
#include <KConfigGroup>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QProcessEnvironment>
#include <QSignalSpy>
#include <QTextStream>

#include <QtWaylandCompositor/QWaylandOutputMode>

#include "mockinputmethodcompositor_config.h"

#define PLASMA_KEYBOARD_UNDER_GDB 0

using namespace Qt::StringLiterals;

/**
 * Whether we are running in a CI environment or not.
 *
 * This is used to adjust timing and wait durations in tests, as CI environments can have unpredictable timing.
 */
static const bool RUNNING_IN_CI = qEnvironmentVariableIsSet("CI");

static const QString MOCK_DBUS_CONNECTION = QStringLiteral("mock-session-bus");
static const QString SCREENSAVER_SERVICE = QStringLiteral("org.freedesktop.ScreenSaver");

void MockCompositorTest::startCompositor()
{
    // create a temporary folder for test configs
    if (!m_home.isValid() || !qputenv("HOME", qPrintable(m_home.path()))) {
        qFatal("Couldn't create temporary home folder for the test");
        return;
    }
    // These take precedence over HOME, and would make the test change the user's own files
    qunsetenv("XDG_CONFIG_HOME");
    qunsetenv("XDG_DATA_HOME");

    {
        KConfig cfg(QStringLiteral("plasmakeyboardrc"));
        KConfigGroup grp(&cfg, QStringLiteral("General"));
        grp.writeEntry(QStringLiteral("enabledKeyboardLayoutIds"), QStringLiteral("org.kde.plasma.keyboard.en_US/mobile-qwerty"));
        grp.writeEntry(QStringLiteral("keyboardNavigationEnabled"), true);
        // Set the long press threshold to max to avoid potential flakiness in CI where timing can be unpredictable.
        grp.writeEntry(QStringLiteral("diacriticsHoldThresholdMs"), 1500);
    }

    startPrivateDBus();

    m_compositor = std::make_unique<QWaylandCompositor>();
    m_socketPath = m_runtimeDir.path() + QLatin1String("/plasma-keyboard-mock-") + QString::number(QCoreApplication::applicationPid());
    m_compositor->setSocketName(m_socketPath.toUtf8());
    m_compositor->setUseHardwareIntegrationExtension(false);
    m_compositor->create();
    QTRY_VERIFY_WITH_TIMEOUT(m_compositor->isCreated(), 2000);

    m_seat = m_compositor->defaultSeat();
    QVERIFY(m_seat);

    m_outputWindow = std::make_unique<QWindow>();
    m_outputWindow->setGeometry(0, 0, 1280, 720);
    m_outputWindow->setTitle(u"Mock Compositor Output"_s);
    m_outputWindow->setVisible(false);

    m_output = std::make_unique<QWaylandOutput>(m_compositor.get(), m_outputWindow.get());
    m_output->setManufacturer(u"Mock"_s);
    m_output->setModel(u"InputMethod"_s);
    m_output->addMode(QWaylandOutputMode(QSize(1280, 720), 60000), true);
    m_output->setCurrentMode(m_output->modes().first());
    m_compositor->setDefaultOutput(m_output.get());

    m_xdgShell = std::make_unique<QWaylandXdgShell>(m_compositor.get());
    m_xdgShell->initialize();

    m_inputMethod = std::make_unique<InputMethodV1>(m_compositor.get());
    m_inputMethod->initialize();

    m_inputPanel = std::make_unique<InputPanelV1>(m_compositor.get());
    m_inputPanel->initialize();
    m_inputMethod->setInputPanel(m_inputPanel.get());

    m_layerShell = std::make_unique<LayerShellV1>(m_compositor.get());
    m_layerShell->initialize();

    m_child = std::make_unique<QProcess>();
    connect(m_child.get(), &QProcess::readyReadStandardError, this, [this] {
        QTextStream(stderr) << m_child->readAllStandardError();
    });
    connect(m_child.get(), &QProcess::readyReadStandardOutput, this, [this] {
        QTextStream(stdout) << m_child->readAllStandardOutput();
    });
    connect(m_child.get(), &QProcess::finished, this, [this] {
        qWarning() << "child state:" << m_child->state() << "error:" << m_child->error() << m_child->errorString() << "exitStatus:" << m_child->exitStatus()
                   << "exitCode:" << m_child->exitCode();
    });
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(u"WAYLAND_DISPLAY"_s, m_socketPath);
    env.insert(u"QT_QUICK_BACKEND"_s, u"software"_s); // Without this plasma-keyboard explodes on alpine for some reason
    if (!m_dbusAddress.isEmpty()) {
        env.insert(u"DBUS_SESSION_BUS_ADDRESS"_s, m_dbusAddress);
    }
    m_child->setProcessEnvironment(env);

#if PLASMA_KEYBOARD_UNDER_GDB
    m_child->setProgram(QStringLiteral("gdb"));
    m_child->setArguments({QStringLiteral("-batch"),
                           QStringLiteral("-ex"),
                           QStringLiteral("set pagination off"),
                           QStringLiteral("-ex"),
                           QStringLiteral("run"),
                           QStringLiteral("-ex"),
                           QStringLiteral("bt"),
                           QStringLiteral("-ex"),
                           QStringLiteral("quit"),
                           QStringLiteral("--args"),
                           QStringLiteral(PLASMA_KEYBOARD_BINARY_PATH)});
#else
    m_child->setProgram(QStringLiteral(PLASMA_KEYBOARD_BINARY_PATH));
#endif
    m_child->start();
    QVERIFY2(m_child->waitForStarted(), qPrintable(m_child->errorString()));

    qInfo().noquote().nospace() << "Compositor running on WAYLAND_DISPLAY=" << m_socketPath << " " << PLASMA_KEYBOARD_BINARY_PATH;
    {
        QSignalSpy spy(m_inputMethod.get(), &InputMethodV1::activated);
        QVERIFY(spy.count() || spy.wait());
    }

    QVERIFY(m_inputMethod->context());
    if (!m_inputMethod->context()->keyboard()) {
        QSignalSpy grabSpy(m_inputMethod->context(), &InputMethodContext::keyboardGrabbed);
        QVERIFY(grabSpy.wait());
    }

    auto *keyboard = m_inputMethod->context()->keyboard();
    QVERIFY(keyboard);
    if (!keyboard->keymapped()) {
        QSignalSpy grabSpy(keyboard, &InputMethodKeyboard::keymapDone);
        QVERIFY(grabSpy.wait());
    }
}

void MockCompositorTest::stopCompositor()
{
    if (m_child) {
        if (m_child->state() != QProcess::NotRunning) {
            m_child->terminate();
            m_child->waitForFinished(2000);
        }
        m_child.reset();
    }

    QDBusConnection::disconnectFromBus(MOCK_DBUS_CONNECTION);
    if (m_dbusDaemon.state() != QProcess::NotRunning) {
        m_dbusDaemon.terminate();
        m_dbusDaemon.waitForFinished(2000);
    }
}

void MockCompositorTest::settle()
{
    QTest::qWait(RUNNING_IN_CI ? 200 : 20);
    wl_display_flush_clients(m_compositor->display());
    QTest::qWait(RUNNING_IN_CI ? 100 : 20);
}

void MockCompositorTest::startPrivateDBus()
{
    m_dbusDaemon.setProgram(u"dbus-daemon"_s);
    m_dbusDaemon.setArguments({u"--session"_s, u"--nofork"_s, u"--nopidfile"_s, u"--print-address=1"_s});
    m_dbusDaemon.start();
    if (!m_dbusDaemon.waitForStarted() || !m_dbusDaemon.waitForReadyRead(5000)) {
        qWarning() << "Could not start dbus-daemon, floating tests will be skipped:" << m_dbusDaemon.errorString();
        return;
    }

    const QString address = QString::fromUtf8(m_dbusDaemon.readLine().trimmed());
    QDBusConnection bus = QDBusConnection::connectToBus(address, MOCK_DBUS_CONNECTION);
    if (!bus.isConnected()) {
        qWarning() << "Could not connect to the private bus, floating tests will be skipped:" << bus.lastError().message();
        return;
    }
    bus.registerObject(u"/VirtualKeyboard"_s, &m_kwinVirtualKeyboard, QDBusConnection::ExportAllProperties | QDBusConnection::ExportAllSignals);
    bus.registerService(u"org.kde.KWin"_s);
    bus.registerObject(u"/ScreenSaver"_s, &m_screenSaver, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals);
    bus.registerService(SCREENSAVER_SERVICE);
    m_dbusAddress = address;
}

bool MockCompositorTest::hasPrivateDBus() const
{
    return !m_dbusAddress.isEmpty();
}

void MockCompositorTest::setScreenSaverAvailable(bool available)
{
    QDBusConnection bus(MOCK_DBUS_CONNECTION);
    QVERIFY(available ? bus.registerService(SCREENSAVER_SERVICE) : bus.unregisterService(SCREENSAVER_SERVICE));
}

void MockCompositorTest::changeSetting(const QString &key, const QVariant &value)
{
    {
        KConfig cfg(QStringLiteral("plasmakeyboardrc"));
        KConfigGroup grp(&cfg, QStringLiteral("General"));
        grp.writeEntry(key, value);
    }

    // Sent by hand rather than with KConfig::Notify, so it goes to the private bus
    qDBusRegisterMetaType<QByteArrayList>();
    qDBusRegisterMetaType<QHash<QString, QByteArrayList>>();
    QDBusMessage message = QDBusMessage::createSignal(u"/plasmakeyboardrc"_s, u"org.kde.kconfig.notify"_s, u"ConfigChanged"_s);
    const QHash<QString, QByteArrayList> changes{{u"General"_s, {key.toUtf8()}}};
    message.setArguments({QVariant::fromValue(changes)});
    QVERIFY(QDBusConnection(MOCK_DBUS_CONNECTION).send(message));
}

void MockCompositorTest::touchPress(QWaylandSurface *surface, const QPointF &position)
{
    m_seat->sendTouchPointPressed(surface, 0, position);
    m_seat->sendTouchFrameEvent(surface->client());
    wl_display_flush_clients(m_compositor->display());
}

void MockCompositorTest::touchMove(QWaylandSurface *surface, const QPointF &position)
{
    m_seat->sendTouchPointMoved(surface, 0, position);
    m_seat->sendTouchFrameEvent(surface->client());
    wl_display_flush_clients(m_compositor->display());
}

void MockCompositorTest::touchRelease(QWaylandSurface *surface, const QPointF &position)
{
    m_seat->sendTouchPointReleased(surface, 0, position);
    m_seat->sendTouchFrameEvent(surface->client());
    wl_display_flush_clients(m_compositor->display());
}

void MockCompositorTest::tap(QWaylandSurface *surface, const QPointF &position)
{
    touchPress(surface, position);
    QTest::qWait(50);
    touchRelease(surface, position);
}

#include "moc_mockcompositortest.cpp"
