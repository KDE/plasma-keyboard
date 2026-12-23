// SPDX-FileCopyrightText: 2026 Aleix Pol <aleixpol@kde.org>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <KConfig>
#include <KConfigGroup>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QPointer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimer>
#include <QWindow>
#include <QtTest/QTest>

#include <memory>

#include <QtWaylandCompositor/QWaylandCompositor>
#include <QtWaylandCompositor/QWaylandCompositorExtension>
#include <QtWaylandCompositor/QWaylandCompositorExtensionTemplate>
#include <QtWaylandCompositor/QWaylandOutput>
#include <QtWaylandCompositor/QWaylandOutputMode>
#include <QtWaylandCompositor/QWaylandSeat>
#include <QtWaylandCompositor/QWaylandSurface>
#include <QtWaylandCompositor/QWaylandXdgShell>
#include <private/qxkbcommon_p.h>

#include "mockinputmethodcompositor_config.h"
#include "qwayland-server-input-method-unstable-v1.h"
#include "qwayland-server-wayland.h"

#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <sys/mman.h>
#include <unistd.h>
#include <xkbcommon/xkbcommon-compose.h>

#define PLASMA_KEYBOARD_UNDER_GDB 0

using namespace Qt::StringLiterals;

/**
 * Whether we are running in a CI environment or not.
 *
 * This is used to adjust timing and wait durations in tests, as CI environments can have unpredictable timing.
 */
static const bool RUNNING_IN_CI = qEnvironmentVariableIsSet("CI");

static int createAnonymousKeymapFile(off_t size)
{
    int fd = -1;
#ifdef MFD_CLOEXEC
    fd = memfd_create("plasma-keyboard-keymap", MFD_CLOEXEC);
    if (fd >= 0) {
        if (ftruncate(fd, size) != 0) {
            close(fd);
            return -1;
        }
        return fd;
    }
#endif
    char name[] = "/tmp/plasma-keyboard-keymap-XXXXXX";
    fd = mkstemp(name);
    if (fd < 0) {
        return -1;
    }
    unlink(name);
    if (ftruncate(fd, size) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

class InputMethodKeyboard : public QObject, public QtWaylandServer::wl_keyboard
{
    Q_OBJECT
public:
    InputMethodKeyboard(wl_client *client, uint32_t id, int version)
        : QtWaylandServer::wl_keyboard(client, id, version)
    {
        initializeKeymap();
        m_timer.start();
    }

    void setFocusSurface(wl_resource *surface)
    {
        if (!surface || m_focusSurface == surface) {
            return;
        }
        m_focusSurface = surface;
        send_enter(++m_serial, m_focusSurface, QByteArray());
    }

    void sendKey(uint32_t key, uint32_t state)
    {
        send_key(++m_serial, static_cast<uint32_t>(m_timer.elapsed()), key, state);
    }

    bool keymapped() const
    {
        return m_keymapped;
    }

    /**
     * Sets an updated XKB keymap built from the given layout and variant.
     * Use this to simulate a compositor keymap change (e.g. switching to us/intl
     * so that dead keys produce the correct keysyms in the child process).
     *
     * @param layout XKB layout name (e.g. "us")
     * @param variant XKB variant name (e.g. "intl"), or nullptr for none
     */
    void setKeymap(const char *layout, const char *variant = nullptr)
    {
        QXkbCommon::ScopedXKBContext context(xkb_context_new(XKB_CONTEXT_NO_FLAGS));
        if (!context) {
            qWarning() << "Failed to create xkb context";
            return;
        }

        xkb_rule_names names = {};
        names.rules = "evdev";
        names.layout = layout;
        names.variant = variant ? variant : "";
        names.options = "compose:menu";

        QXkbCommon::ScopedXKBKeymap keymap(xkb_keymap_new_from_names(context.get(), &names, XKB_KEYMAP_COMPILE_NO_FLAGS));
        if (!keymap) {
            qWarning() << "Failed to create xkb keymap for layout" << layout << variant;
            return;
        }

        char *mapStr = xkb_keymap_get_as_string(keymap.get(), XKB_KEYMAP_FORMAT_TEXT_V1);
        if (!mapStr) {
            qWarning() << "Failed to get xkb keymap string";
            return;
        }

        const QByteArray mapData(mapStr);
        free(mapStr);

        const int fd = createAnonymousKeymapFile(mapData.size() + 1);
        if (fd < 0) {
            qWarning() << "Failed to create keymap file";
            return;
        }

        if (write(fd, mapData.constData(), mapData.size()) != mapData.size()) {
            close(fd);
            qWarning() << "Failed to write keymap";
            return;
        }
        if (write(fd, "\0", 1) != 1) {
            close(fd);
            qWarning() << "Failed to write keymap terminator";
            return;
        }
        if (lseek(fd, 0, SEEK_SET) < 0) {
            close(fd);
            qWarning() << "Failed to seek keymap file";
            return;
        }

        send_keymap(WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1, fd, mapData.size() + 1);
        close(fd);
    }

Q_SIGNALS:
    void keymapDone();

private:
    void initializeKeymap()
    {
        setKeymap("us");
        m_keymapped = true;
        Q_EMIT keymapDone();
    }

    bool m_keymapped = false;
    uint32_t m_serial = 0;
    QElapsedTimer m_timer;
    wl_resource *m_focusSurface = nullptr;
};

class InputMethodContext : public QObject, public QtWaylandServer::zwp_input_method_context_v1
{
    Q_OBJECT

public:
    explicit InputMethodContext(wl_resource *focusSurface, QObject *parent = nullptr)
        : QObject(parent)
        , m_focusSurface(focusSurface)
    {
        m_xkbContext.reset(xkb_context_new(XKB_CONTEXT_NO_FLAGS));
        xkb_rule_names names = {};
        names.rules = "evdev";
        names.layout = "us";
        m_xkbKeymap.reset(xkb_keymap_new_from_names(m_xkbContext.get(), &names, XKB_KEYMAP_COMPILE_NO_FLAGS));
        m_xkbState.reset(xkb_state_new(m_xkbKeymap.get()));
    }

    InputMethodKeyboard *keyboard() const
    {
        return m_keyboard.get();
    }

Q_SIGNALS:
    void keyboardGrabbed();
    void commitStringChanged(const QString &commitString);
    void keysymReceived(uint32_t sym, uint32_t state);
    void keyReceived(uint32_t key, uint32_t state);

public:
    /*!
     * Queue a surrounding-text update for the client.
     *
     * The caller must flush the compositor's clients for it to be delivered.
     *
     * @param text The text around the cursor.
     * @param cursor The cursor position as a UTF-8 byte offset into text.
     * @param anchor The selection anchor as a UTF-8 byte offset into text.
     */
    void sendSurroundingText(const QString &text, uint32_t cursor, uint32_t anchor)
    {
        // The context is created with add(), so there is no default resource to send to.
        const auto resources = resourceMap();
        for (auto *resource : resources) {
            send_surrounding_text(resource->handle, text, cursor, anchor);
        }
    }

    /*!
     * Queue a content-type update for the client.
     *
     * The caller must flush the compositor's clients for it to be delivered.
     *
     * @param hint The text-input-v1 content hint flags.
     * @param purpose The text-input-v1 content purpose.
     */
    void sendContentType(uint32_t hint, uint32_t purpose)
    {
        const auto resources = resourceMap();
        for (auto *resource : resources) {
            send_content_type(resource->handle, hint, purpose);
        }
    }

    /*!
     * Text-changing requests received from the client, in the order they arrived.
     *
     * Each entry is either "delete <index> <length>" or "commit <text>".
     */
    QStringList textRequests() const
    {
        return m_textRequests;
    }

    /*! Forget the recorded text-changing requests. */
    void clearTextRequests()
    {
        m_textRequests.clear();
    }

protected:
    void zwp_input_method_context_v1_destroy(Resource *resource) override
    {
        wl_resource_destroy(resource->handle);
    }

    void zwp_input_method_context_v1_commit_string(Resource *resource, uint32_t serial, const QString &text) override
    {
        Q_UNUSED(resource);
        qInfo().noquote() << "commit_string" << serial << text;
        m_textRequests.append(QStringLiteral("commit ") + text);
        Q_EMIT commitStringChanged(text);
    }

    void zwp_input_method_context_v1_preedit_string(Resource *resource, uint32_t serial, const QString &text, const QString &commit) override
    {
        Q_UNUSED(resource);
        qInfo().noquote() << "preedit_string" << serial << text << commit;
    }

    void zwp_input_method_context_v1_delete_surrounding_text(Resource *resource, int32_t index, uint32_t length) override
    {
        Q_UNUSED(resource);
        qInfo() << "delete_surrounding_text" << index << length;
        m_textRequests.append(QStringLiteral("delete %1 %2").arg(index).arg(length));
    }

    void zwp_input_method_context_v1_keysym(Resource *resource, uint32_t serial, uint32_t time, uint32_t sym, uint32_t state, uint32_t modifiers) override
    {
        Q_UNUSED(resource);
        qInfo() << "keysym" << serial << time << sym << state << modifiers;
        Q_EMIT keysymReceived(sym, state);
    }

    void zwp_input_method_context_v1_grab_keyboard(Resource *resource, uint32_t keyboard) override
    {
        m_keyboard = std::make_unique<InputMethodKeyboard>(resource->client(), keyboard, resource->version());
        m_keyboard->setFocusSurface(m_focusSurface);
        Q_EMIT keyboardGrabbed();
        qInfo() << "input_method_context grab_keyboard";
    }

    void zwp_input_method_context_v1_key(Resource *resource, uint32_t serial, uint32_t time, uint32_t key, uint32_t state) override
    {
        Q_UNUSED(resource);
        Q_UNUSED(serial);
        Q_UNUSED(time);
        Q_EMIT keyReceived(key, state);
        // Treat both PRESSED and REPEATED as press events (real compositors process
        // auto-repeat keys the same way, using REPEATED to inform clients that this is an
        // auto-repeat event).
        if (state != WL_KEYBOARD_KEY_STATE_PRESSED && state != WL_KEYBOARD_KEY_STATE_REPEATED) {
            return;
        }
        const uint32_t code = key + 8; // XKB keycode = Linux scancode + 8
        char buf[8] = {};
        xkb_state_key_get_utf8(m_xkbState.get(), code, buf, sizeof(buf));
        const QString text = QString::fromUtf8(buf);
        if (!text.isEmpty()) {
            qInfo().noquote() << "raw key commit_string" << text;
            Q_EMIT commitStringChanged(text);
        }
    }

    void zwp_input_method_context_v1_modifiers(Resource *resource,
                                               uint32_t serial,
                                               uint32_t mods_depressed,
                                               uint32_t mods_latched,
                                               uint32_t mods_locked,
                                               uint32_t group) override
    {
        Q_UNUSED(resource);
        Q_UNUSED(serial);
        xkb_state_update_mask(m_xkbState.get(), mods_depressed, mods_latched, mods_locked, 0, 0, group);
    }

private:
    QStringList m_textRequests;
    std::unique_ptr<InputMethodKeyboard> m_keyboard;
    wl_resource *m_focusSurface = nullptr;
    QXkbCommon::ScopedXKBContext m_xkbContext;
    QXkbCommon::ScopedXKBKeymap m_xkbKeymap;
    QXkbCommon::ScopedXKBState m_xkbState;
};

class InputPanelSurface : public QObject, public QtWaylandServer::zwp_input_panel_surface_v1
{
    Q_OBJECT

public:
    InputPanelSurface(QWaylandSurface *surface, wl_client *client, uint32_t id, int version, QObject *parent = nullptr)
        : QObject(parent)
        , QtWaylandServer::zwp_input_panel_surface_v1(client, id, version)
        , m_surface(surface)
    {
    }

Q_SIGNALS:
    void toplevelRequested();
    void overlayRequested();

protected:
    void zwp_input_panel_surface_v1_set_toplevel(Resource *resource, wl_resource *output, uint32_t position) override
    {
        Q_UNUSED(resource);
        Q_UNUSED(output);
        Q_UNUSED(position);
        Q_EMIT toplevelRequested();
        qInfo() << "input_panel_surface set_toplevel";
    }

    void zwp_input_panel_surface_v1_set_overlay_panel(Resource *resource) override
    {
        Q_UNUSED(resource);
        Q_EMIT overlayRequested();
        qInfo() << "input_panel_surface set_overlay_panel";
    }

    void zwp_input_panel_surface_v1_destroy_resource(Resource *resource) override
    {
        Q_UNUSED(resource);
        delete this;
    }

private:
    QWaylandSurface *m_surface = nullptr;
};

class InputPanelV1 : public QWaylandCompositorExtensionTemplate<InputPanelV1>, public QtWaylandServer::zwp_input_panel_v1
{
    Q_OBJECT

public:
    explicit InputPanelV1(QWaylandCompositor *compositor)
        : QWaylandCompositorExtensionTemplate<InputPanelV1>(compositor)
    {
    }

    void initialize() override
    {
        QWaylandCompositorExtensionTemplate::initialize();
        auto *compositor = static_cast<QWaylandCompositor *>(extensionContainer());
        if (!compositor) {
            qWarning() << "No compositor available when initializing input panel";
            return;
        }
        init(compositor->display(), interfaceVersion());
    }

    int overlayPanelCount() const
    {
        return m_overlayPanelCount;
    }

    int toplevelPanelCount() const
    {
        return m_toplevelPanelCount;
    }

    wl_resource *surfaceResource() const
    {
        return m_surfaceResource;
    }

    QWaylandSurface *surface() const
    {
        return m_surface;
    }

    /*! The surface last given the overlay panel role, or nullptr once it is destroyed. */
    QWaylandSurface *overlaySurface() const
    {
        return m_overlaySurface;
    }

Q_SIGNALS:
    void inputPanelSurfaceCreated();
    void overlayPanelRequested();
    void toplevelPanelRequested();

protected:
    void zwp_input_panel_v1_get_input_panel_surface(Resource *resource, uint32_t id, wl_resource *surface) override
    {
        auto *wlSurface = QWaylandSurface::fromResource(surface);
        if (!wlSurface) {
            qWarning() << "input_panel_surface requested for unknown surface";
            return;
        }

        m_surfaceResource = surface;
        m_surface = wlSurface;
        connect(wlSurface, &QWaylandSurface::surfaceDestroyed, this, [this, wlSurface] {
            if (m_surface == wlSurface) {
                m_surface = nullptr;
                m_surfaceResource = nullptr;
            }
        });
        connect(wlSurface, &QWaylandSurface::damaged, this, [this, wlSurface] {
            wlSurface->frameStarted();
            wlSurface->sendFrameCallbacks();
        });

        auto *panelSurface = new InputPanelSurface(wlSurface, resource->client(), id, resource->version(), this);
        connect(panelSurface, &InputPanelSurface::toplevelRequested, this, [this] {
            ++m_toplevelPanelCount;
            Q_EMIT toplevelPanelRequested();
        });
        connect(panelSurface, &InputPanelSurface::overlayRequested, this, [this, overlay = QPointer<QWaylandSurface>(wlSurface)] {
            m_overlaySurface = overlay;
            ++m_overlayPanelCount;
            Q_EMIT overlayPanelRequested();
        });
        Q_EMIT inputPanelSurfaceCreated();
        qInfo() << "input_panel_surface created";
    }

private:
    int m_overlayPanelCount = 0;
    int m_toplevelPanelCount = 0;
    wl_resource *m_surfaceResource = nullptr;
    QWaylandSurface *m_surface = nullptr;
    QPointer<QWaylandSurface> m_overlaySurface;
};

class InputMethodV1 : public QWaylandCompositorExtensionTemplate<InputMethodV1>, public QtWaylandServer::zwp_input_method_v1
{
    Q_OBJECT
public:
    explicit InputMethodV1(QWaylandCompositor *compositor)
        : QWaylandCompositorExtensionTemplate<InputMethodV1>(compositor)
    {
    }

    void setInputPanel(InputPanelV1 *inputPanel)
    {
        m_inputPanel = inputPanel;
    }

    void initialize() override
    {
        QWaylandCompositorExtensionTemplate::initialize();
        auto *compositor = static_cast<QWaylandCompositor *>(extensionContainer());
        if (!compositor) {
            qWarning() << "No compositor available when initializing input method";
            return;
        }
        init(compositor->display(), interfaceVersion());
    }

    void sendActivate()
    {
        if (m_context) {
            return;
        }

        const wl_resource *focusSurface = m_inputPanel ? m_inputPanel->surfaceResource() : nullptr;
        m_context = std::make_unique<InputMethodContext>(const_cast<wl_resource *>(focusSurface), this);
        for (auto *resource : resourceMap()) {
            auto *contextResource = m_context->add(resource->client(), resource->version());
            send_activate(resource->handle, contextResource->handle);
        }
        qInfo() << "input_method_v1 activated";
        Q_EMIT activated();
    }

    void sendDeactivate()
    {
        if (!m_context) {
            return;
        }

        for (auto *resource : resourceMap()) {
            auto *contextResource = m_context->resourceMap().value(resource->client());
            if (contextResource) {
                send_deactivate(resource->handle, contextResource->handle);
            }
        }
        m_context.reset();
        qInfo() << "input_method_v1 deactivated";
    }

    InputMethodContext *context() const
    {
        return m_context.get();
    }

Q_SIGNALS:
    void activated();

protected:
    void zwp_input_method_v1_bind_resource(Resource *resource) override
    {
        if (m_context) {
            auto *contextResource = m_context->add(resource->client(), resource->version());
            send_activate(resource->handle, contextResource->handle);
            return;
        }

        if (!m_autoActivate || m_activatePending) {
            return;
        }

        m_activatePending = true;
        QTimer::singleShot(m_activateDelayMs, this, [this] {
            m_activatePending = false;
            sendActivate();
        });
    }

private:
    const bool m_autoActivate = true;
    const int m_activateDelayMs = 200;

    bool m_activatePending = false;
    std::unique_ptr<InputMethodContext> m_context;
    InputPanelV1 *m_inputPanel = nullptr;
};

class MockInputMethodCompositorTest : public QObject
{
    Q_OBJECT

public:
    MockInputMethodCompositorTest() = default;

private Q_SLOTS:
    void initTestCase()
    {
        // create a temporary folder for test configs
        if (!m_home.isValid() || !qputenv("HOME", qPrintable(m_home.path()))) {
            qFatal("Couldn't create temporary home folder for the test");
            return;
        }

        {
            KConfig cfg(QStringLiteral("plasmakeyboardrc"));
            KConfigGroup grp(&cfg, QStringLiteral("General"));
            grp.writeEntry(QStringLiteral("enabledKeyboardLayoutIds"), QStringLiteral("org.kde.plasma.keyboard.en/mobile-qwerty"));
            grp.writeEntry(QStringLiteral("keyboardNavigationEnabled"), true);
            // Set the long press threshold to max to avoid potential flakiness in CI where timing can be unpredictable.
            grp.writeEntry(QStringLiteral("diacriticsHoldThresholdMs"), 1500);

            // Text expansion Matches. Triggers start with ':' so the key tests, which never
            // send surrounding text, are unaffected.
            KConfigGroup sig(&cfg, QStringLiteral("Match-00000000-0000-4000-8000-000000000001"));
            sig.writeEntry(QStringLiteral("Trigger"), QStringLiteral(":sig"));
            sig.writeEntry(QStringLiteral("Replacement"), QStringLiteral("Kind regards"));

            // Two Matches sharing a prefix, for the Suggestion list.
            KConfigGroup hello(&cfg, QStringLiteral("Match-00000000-0000-4000-8000-000000000002"));
            hello.writeEntry(QStringLiteral("Trigger"), QStringLiteral(":hello"));
            hello.writeEntry(QStringLiteral("Replacement"), QStringLiteral("Hello there"));
            KConfigGroup help(&cfg, QStringLiteral("Match-00000000-0000-4000-8000-000000000003"));
            help.writeEntry(QStringLiteral("Trigger"), QStringLiteral(":help"));
            help.writeEntry(QStringLiteral("Replacement"), QStringLiteral("Help me"));

            // More Matches than the Suggestion list shows, stored out of order, and Matches with
            // non-ASCII, multiword, multiline and Variable content.
            const QList<std::pair<QString, QString>> others{
                {u":ov4"_s, u"four"_s},
                {u":ov2"_s, u"two"_s},
                {u":ov5"_s, u"five"_s},
                {u":ov1"_s, u"one"_s},
                {u":ov3"_s, u"three"_s},
                {u":né!"_s, u"née"_s},
                {u"my addr"_s, u"1 Main Street"_s},
                {u":date"_s, u"Today is\n{{date}}"_s},
            };
            int id = 4;
            for (const auto &[trigger, replacement] : others) {
                KConfigGroup group(&cfg, u"Match-00000000-0000-4000-8000-%1"_s.arg(id++, 12, 10, u'0'));
                group.writeEntry(QStringLiteral("Trigger"), trigger);
                group.writeEntry(QStringLiteral("Replacement"), replacement);
            }
        }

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

    /**
     * Clean up after each test function.
     *
     * Drains any pending Wayland events from the preceding test so that
     * stale events/responses do not bleed into the next test.
     *
     * Uses longer waits in CI environments (where timing is less predictable)
     * and shorter waits locally to keep iteration fast.
     */
    void cleanup()
    {
        QTest::qWait(RUNNING_IN_CI ? 200 : 20);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(RUNNING_IN_CI ? 100 : 20);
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

        constexpr int touchId = 0;
        m_seat->sendTouchPointPressed(surface, touchId, position);
        m_seat->sendTouchFrameEvent(surface->client());
        wl_display_flush_clients(m_compositor->display());

        QTest::qWait(50);

        m_seat->sendTouchPointReleased(surface, touchId, position);
        m_seat->sendTouchFrameEvent(surface->client());
        wl_display_flush_clients(m_compositor->display());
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
        const qreal keyboardHeight = std::max(surfaceSize.height() * 0.3, 150.0);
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

    /*!
     * Record which surrounding-text updates make the controller expand a Trigger.
     *
     * Covers a baseline update, one-character typing, a split text/cursor update, a
     * cursor-only move, and the echo that follows a replacement.
     */
    void testSurroundingTextUpdatesExpandOnlyOnTyping()
    {
        auto *context = m_inputMethod->context();
        QVERIFY(context);

        const int settleMs = RUNNING_IN_CI ? 300 : 150;
        auto send = [&](const QString &text, uint32_t cursor) {
            context->sendSurroundingText(text, cursor, cursor);
            wl_display_flush_clients(m_compositor->display());
            QTest::qWait(settleMs);
        };

        // Baseline, then typing one character at a time until the Trigger is complete.
        context->clearTextRequests();
        send(QStringLiteral("hi "), 3);
        send(QStringLiteral("hi :"), 4);
        send(QStringLiteral("hi :s"), 5);
        send(QStringLiteral("hi :si"), 6);
        QVERIFY2(context->textRequests().isEmpty(), "A partial Trigger must not replace anything");
        send(QStringLiteral("hi :sig"), 7);
        QCOMPARE(context->textRequests(), (QStringList{QStringLiteral("delete -4 4"), QStringLiteral("commit Kind regards")}));

        // The echo of our own replacement must not expand again.
        context->clearTextRequests();
        send(QStringLiteral("hi Kind regards"), 15);
        QVERIFY(context->textRequests().isEmpty());

        // A client sending the text and the cursor as separate updates still counts as typing.
        send(QStringLiteral("ok :si"), 6);
        context->sendSurroundingText(QStringLiteral("ok :sig"), 6, 6);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(20);
        context->sendSurroundingText(QStringLiteral("ok :sig"), 7, 7);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(settleMs);
        QCOMPARE(context->textRequests(), (QStringList{QStringLiteral("delete -4 4"), QStringLiteral("commit Kind regards")}));

        // Moving the cursor to the end of an existing Trigger is not typing.
        context->clearTextRequests();
        send(QStringLiteral("hi :sig"), 3);
        send(QStringLiteral("hi :sig"), 7);
        QVERIFY(context->textRequests().isEmpty());
    }

    /*!
     * Tab and Enter pass through until a row is selected, then accept it.
     *
     * Down selects the first row and Up the last; both are consumed.
     */
    void testSuggestionKeysAcceptOnlyAfterSelecting()
    {
        openSuggestionList();
        auto *context = m_inputMethod->context();

        // Nothing is selected, so Tab and Enter are ordinary keys.
        QCOMPARE(pressKey(KEY_TAB), passedThrough(KEY_TAB));
        QCOMPARE(pressKey(KEY_ENTER), passedThrough(KEY_ENTER));
        QVERIFY(context->textRequests().isEmpty());

        // Down is consumed and selects the first row (:hello); Tab accepts it.
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{QStringLiteral("delete -3 3"), QStringLiteral("commit Hello there")}));

        // The list is gone and nothing is selected, so Tab is an ordinary key again.
        context->clearTextRequests();
        QCOMPARE(pressKey(KEY_TAB), passedThrough(KEY_TAB));
        QVERIFY(context->textRequests().isEmpty());
    }

    void testSuggestionSelectionMovesAndClamps()
    {
        auto *context = m_inputMethod->context();

        // Up from nothing selects the last row (:help).
        openSuggestionList();
        QVERIFY(pressKey(KEY_UP).isEmpty());
        QVERIFY(pressKey(KEY_ENTER).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{QStringLiteral("delete -3 3"), QStringLiteral("commit Help me")}));

        // Down twice stops at the last row, and Up moves back one.
        openSuggestionList();
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        QVERIFY(pressKey(KEY_UP).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{QStringLiteral("delete -3 3"), QStringLiteral("commit Hello there")}));
    }

    /*!
     * Holding a key that closed the list sends the client nothing, not even repeats.
     *
     * The release is withheld too, so a forwarded repeat would leave the key stuck.
     */
    void testHoldingKeyThatClosedListSendsNothing()
    {
        auto *context = m_inputMethod->context();
        QSignalSpy keySpy(context, &InputMethodContext::keyReceived);

        for (const int key : {KEY_ENTER, KEY_TAB}) {
            openSuggestionList();
            QVERIFY(pressKey(KEY_DOWN).isEmpty());
            keySpy.clear();
            sendKeyWithRepeat(key);
            QTest::qWait(RUNNING_IN_CI ? 200 : 80);
            QCOMPARE(keySpy.count(), 0);
            QCOMPARE(context->textRequests(), (QStringList{u"delete -3 3"_s, u"commit Hello there"_s}));
            // Once released, the key works normally again.
            QCOMPARE(pressKey(key), passedThrough(key));
        }

        openSuggestionList();
        keySpy.clear();
        sendKeyWithRepeat(KEY_ESC);
        QTest::qWait(RUNNING_IN_CI ? 200 : 80);
        QCOMPARE(keySpy.count(), 0);
        QCOMPARE(overlayHeight(), 0);
        QCOMPARE(pressKey(KEY_ESC), passedThrough(KEY_ESC));
    }

    /*! Terminals get neither Suggestions nor expansion, even if they report their text. */
    void testTerminalsAreLeftAlone()
    {
        constexpr uint32_t purposeNormal = 0;
        constexpr uint32_t purposeTerminal = 12;
        auto *context = m_inputMethod->context();
        const auto restorePurpose = qScopeGuard([&] {
            context->sendContentType(0, purposeNormal);
            wl_display_flush_clients(m_compositor->display());
        });

        context->sendContentType(0, purposeTerminal);
        typeAfterText(u":si"_s);
        QCOMPARE(overlayHeight(), 0);
        sendSurrounding(u"ok :sig"_s, 7);
        QVERIFY(context->textRequests().isEmpty());
        // Backspace refreshes the list elsewhere, so it must not open one here either.
        sendSurrounding(u"ok :si"_s, 6);
        QCOMPARE(overlayHeight(), 0);

        // The same text in an ordinary field does open the list.
        context->sendContentType(0, purposeNormal);
        typeAfterText(u":si"_s);
        QTRY_VERIFY(overlayHeight() > 0);
    }

    /*!
     * Typing on a physical keyboard expands Triggers and opens the Suggestion list.
     *
     * Keys that offer diacritics are forwarded by the controller itself, so the client's text
     * update arrives as the echo of a request, unlike an update that comes on its own.
     */
    void testPhysicalTypingExpandsAndSuggests()
    {
        auto *context = m_inputMethod->context();
        sendSurrounding(u"physical "_s, 9);
        sendSurrounding(u"ok "_s, 3);
        sendSurrounding(u"ok :"_s, 4);

        // Both keys offer diacritics.
        typeKey(KEY_S, u"ok :s"_s);
        typeKey(KEY_I, u"ok :si"_s);
        QTRY_VERIFY(overlayHeight() > 0);

        context->clearTextRequests();
        typeKey(KEY_G, u"ok :sig"_s);
        QTRY_COMPARE(context->textRequests(), (QStringList{u"delete -4 4"_s, u"commit Kind regards"_s}));
        QTRY_COMPARE(overlayHeight(), 0);
    }

    /*! Releasing a key while the list is open must not leave it pending. */
    void testPhysicalTypingWithListOpen()
    {
        auto *context = m_inputMethod->context();
        sendSurrounding(u"double "_s, 7);
        sendSurrounding(u"ok "_s, 3);
        sendSurrounding(u"ok :"_s, 4);
        typeKey(KEY_H, u"ok :h"_s);
        typeKey(KEY_E, u"ok :he"_s);
        typeKey(KEY_L, u"ok :hel"_s);
        QTRY_VERIFY(overlayHeight() > 0);
        const int twoRows = overlayHeight();
        typeKey(KEY_L, u"ok :hell"_s);
        QTRY_VERIFY(overlayHeight() > 0 && overlayHeight() < twoRows);

        // A repeated update changes nothing.
        sendSurrounding(u"ok :hell"_s, 8);
        QVERIFY(overlayHeight() > 0);

        // The first Backspace already widens the list.
        sendSurrounding(u"ok :hel"_s, 7);
        QTRY_COMPARE(overlayHeight(), twoRows);

        // The second "l" was released, so no diacritics overlay may replace the list.
        typeKey(KEY_L, u"ok :hell"_s);
        QTest::qWait(1700);
        context->clearTextRequests();
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{u"delete -5 5"_s, u"commit Hello there"_s}));
    }

    /*! Escape lasts for the whole word, even past the point where nothing matches. */
    void testEscapeSurvivesTypingAndBackspace()
    {
        openSuggestionList();
        QVERIFY(pressKey(KEY_ESC).isEmpty());
        sendSurrounding(u"ok :hex"_s, 7);
        sendSurrounding(u"ok :hexy"_s, 8);
        sendSurrounding(u"ok :hexy"_s, 8);
        sendSurrounding(u"ok :hex"_s, 7);
        sendSurrounding(u"ok :he"_s, 6);
        QCOMPARE(overlayHeight(), 0);
    }

    /*! A compose sequence can type part of a Trigger while the list is open. */
    void testComposeWithListOpen()
    {
        auto *context = m_inputMethod->context();
        const auto composeAfterN = [&] {
            sendSurrounding(u"compose "_s, 8);
            sendSurrounding(u"ok "_s, 3);
            sendSurrounding(u"ok :"_s, 4);
            typeKey(KEY_N, u"ok :n"_s);
            QTRY_VERIFY(overlayHeight() > 0);

            context->clearTextRequests();
            sendKey(KEY_COMPOSE, 10);
            QTest::qWait(100);
            QVERIFY2(overlayHeight() > 0, "Starting a compose sequence must not close the list");
            sendKey(KEY_APOSTROPHE, 10);
            sendKey(KEY_E, 10);
            QTRY_COMPARE(context->textRequests(), QStringList{u"commit é"_s});
            sendSurrounding(u"ok :né"_s, 7);
            QVERIFY(overlayHeight() > 0);
            context->clearTextRequests();
        };

        composeAfterN();
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{u"delete -4 4"_s, u"commit née"_s}));

        // The first Backspace after a composed character is seen.
        composeAfterN();
        sendSurrounding(u"ok :n"_s, 5);
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{u"delete -2 2"_s, u"commit née"_s}));
    }

    /*! The compose key works while the previously typed key is still held, as in fast typing. */
    void testComposeWhilePreviousKeyIsHeld()
    {
        auto *context = m_inputMethod->context();
        auto *keyboard = context->keyboard();
        context->clearTextRequests();

        keyboard->sendKey(KEY_A, WL_KEYBOARD_KEY_STATE_PRESSED);
        keyboard->sendKey(KEY_COMPOSE, WL_KEYBOARD_KEY_STATE_PRESSED);
        keyboard->sendKey(KEY_A, WL_KEYBOARD_KEY_STATE_RELEASED);
        keyboard->sendKey(KEY_COMPOSE, WL_KEYBOARD_KEY_STATE_RELEASED);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(50);
        sendKey(KEY_APOSTROPHE, 10);
        sendKey(KEY_E, 10);
        QTRY_COMPARE(context->textRequests(), QStringList{u"commit é"_s});
    }

    /*! Settings saved by another process apply without restarting the keyboard. */
    void testChangedSettingAppliesWithoutRestart()
    {
        const auto setHoldThreshold = [](int ms) {
            KConfig cfg(u"plasmakeyboardrc"_s, KConfig::SimpleConfig);
            cfg.group(u"General"_s).writeEntry("diacriticsHoldThresholdMs", ms);
            QVERIFY(cfg.sync());
            QTest::qWait(1000);
        };
        const auto restore = qScopeGuard([&] {
            setHoldThreshold(1500);
        });

        // Shorter than the configured threshold, so nothing opens.
        QSignalSpy overlaySpy(m_inputPanel.get(), &InputPanelV1::overlayPanelRequested);
        sendKey(KEY_A, 900);
        QTest::qWait(100);
        QVERIFY(overlaySpy.isEmpty());

        setHoldThreshold(300);
        sendKey(KEY_A, 900);
        QTRY_VERIFY(!overlaySpy.isEmpty());
        sendKey(KEY_ESC, 20);
        QTRY_COMPARE(overlayHeight(), 0);
    }

    /*! Editing a Match while the keyboard runs closes an open list and applies to later typing. */
    void testEditedMatchAppliesWithoutRestart()
    {
        auto *context = m_inputMethod->context();
        const auto setHello = [](const QString &replacement) {
            KConfig cfg(u"plasmakeyboardrc"_s, KConfig::SimpleConfig);
            cfg.group(u"Match-00000000-0000-4000-8000-000000000002"_s).writeEntry("Replacement", replacement);
            QVERIFY(cfg.sync());
        };
        const auto restore = qScopeGuard([&] {
            setHello(u"Hello there"_s);
            QTest::qWait(1000);
        });

        openSuggestionList();
        QTRY_VERIFY(overlayHeight() > 0);
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        setHello(u"Changed"_s);
        QTRY_COMPARE(overlayHeight(), 0);
        QCOMPARE(pressKey(KEY_TAB), passedThrough(KEY_TAB));
        QVERIFY(context->textRequests().isEmpty());

        openSuggestionList();
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{u"delete -3 3"_s, u"commit Changed"_s}));
    }

    void testChangingListClearsSelection()
    {
        openSuggestionList();
        auto *context = m_inputMethod->context();

        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        sendSurrounding(QStringLiteral("ok :hel"), 7);
        QCOMPARE(pressKey(KEY_TAB), passedThrough(KEY_TAB));
        QVERIFY(context->textRequests().isEmpty());
    }

    void testSuggestionTypingNarrowsListAndBackspaceWidensIt()
    {
        openSuggestionList();
        auto *context = m_inputMethod->context();

        // ":hel" still matches both; ":hell" leaves only :hello, so Up selects it.
        sendSurrounding(QStringLiteral("ok :hel"), 7);
        sendSurrounding(QStringLiteral("ok :hell"), 8);
        QVERIFY(pressKey(KEY_UP).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{QStringLiteral("delete -5 5"), QStringLiteral("commit Hello there")}));

        // Backspacing from ":hell" to ":hel" widens the list again without expanding anything.
        openSuggestionList();
        sendSurrounding(QStringLiteral("ok :hel"), 7);
        sendSurrounding(QStringLiteral("ok :hell"), 8);
        sendSurrounding(QStringLiteral("ok :hel"), 7);
        QVERIFY(context->textRequests().isEmpty());
        QVERIFY(pressKey(KEY_UP).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{QStringLiteral("delete -4 4"), QStringLiteral("commit Help me")}));
    }

    void testBackspacingIntoCompleteTriggerDoesNotExpand()
    {
        openSuggestionList();
        auto *context = m_inputMethod->context();

        sendSurrounding(QStringLiteral("ok :helpx"), 9);
        sendSurrounding(QStringLiteral("ok :help"), 8);
        QVERIFY2(context->textRequests().isEmpty(), "Backspacing into a Trigger must not expand it");
    }

    void testEscapeHidesListUntilNextWord()
    {
        openSuggestionList();

        auto *context = m_inputMethod->context();

        // Escape is consumed, and the list stays hidden while the same word is typed. (Down
        // is also used by the on-screen keyboard's navigation, so Tab shows whether a row
        // was selected.)
        QVERIFY(pressKey(KEY_ESC).isEmpty());
        sendSurrounding(QStringLiteral("ok :hel"), 7);
        pressKey(KEY_DOWN);
        QCOMPARE(pressKey(KEY_TAB), passedThrough(KEY_TAB));
        QVERIFY(context->textRequests().isEmpty());

        // A new word brings the list back.
        sendSurrounding(QStringLiteral("ok :hel "), 8);
        sendSurrounding(QStringLiteral("ok :hel :"), 9);
        sendSurrounding(QStringLiteral("ok :hel :h"), 10);
        sendSurrounding(QStringLiteral("ok :hel :he"), 11);
        pressKey(KEY_DOWN);
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{QStringLiteral("delete -3 3"), QStringLiteral("commit Hello there")}));
    }

    void testStaleSuggestionIsNeverAccepted()
    {
        auto *context = m_inputMethod->context();

        // The cursor moved away after the row was selected.
        openSuggestionList();
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        sendSurrounding(QStringLiteral("ok :he"), 1);
        QCOMPARE(pressKey(KEY_TAB), passedThrough(KEY_TAB));
        QVERIFY(context->textRequests().isEmpty());

        // Part of the text is selected.
        openSuggestionList();
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        context->sendSurroundingText(QStringLiteral("ok :he"), 6, 3);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(RUNNING_IN_CI ? 300 : 150);
        QCOMPARE(pressKey(KEY_TAB), passedThrough(KEY_TAB));
        QVERIFY(context->textRequests().isEmpty());
    }

    void testSuggestionReplacementEchoDoesNotExpandAgain()
    {
        auto *context = m_inputMethod->context();
        openSuggestionList();
        QVERIFY(pressKey(KEY_DOWN).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests().size(), 2);
        context->clearTextRequests();

        // The text field now holds the Replacement; its echo must not do anything.
        sendSurrounding(QStringLiteral("ok Hello there"), 14);
        QVERIFY(context->textRequests().isEmpty());
    }

    /*! The list is only shown from two characters, and its height follows the number of rows. */
    void testSuggestionListSizeFollowsRows()
    {
        typeAfterText(u":"_s);
        QTRY_COMPARE(overlayHeight(), 0);

        openSuggestionList();
        QTRY_VERIFY(overlayHeight() > 0);
        const int twoRows = overlayHeight();

        sendSurrounding(u"ok :hel"_s, 7);
        sendSurrounding(u"ok :hell"_s, 8);
        QTRY_VERIFY(overlayHeight() > 0 && overlayHeight() < twoRows);

        sendSurrounding(u"ok :hellx"_s, 9);
        QTRY_COMPARE(overlayHeight(), 0);

        // Three rows and the "+2 more" line.
        typeAfterText(u":ov"_s);
        QTRY_VERIFY(overlayHeight() > twoRows);
    }

    /*! Only the first three Matches in Trigger order are offered. */
    void testSuggestionListOffersFirstThreeInTriggerOrder()
    {
        auto *context = m_inputMethod->context();
        typeAfterText(u":ov"_s);
        QVERIFY(pressKey(KEY_UP).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{u"delete -3 3"_s, u"commit three"_s}));
    }

    void testTappingRowAcceptsIt()
    {
        auto *context = m_inputMethod->context();
        const QList<std::pair<double, QString>> rows{{0.25, u"commit Hello there"_s}, {0.75, u"commit Help me"_s}};
        for (const auto &[heightFraction, commit] : rows) {
            openSuggestionList();
            QTRY_VERIFY(overlayHeight() > 0);
            tapOverlay(heightFraction);
            QTRY_COMPARE(context->textRequests(), (QStringList{u"delete -3 3"_s, commit}));
            QTRY_COMPARE(overlayHeight(), 0);
        }
    }

    void testDigitsKeepTheirNormalBehavior()
    {
        auto *context = m_inputMethod->context();
        openSuggestionList();
        QCOMPARE(pressKey(KEY_2), passedThrough(KEY_2));
        QVERIFY(context->textRequests().isEmpty());
        QVERIFY(overlayHeight() > 0);
    }

    void testUnicodeMultiwordAndVariableSuggestions()
    {
        auto *context = m_inputMethod->context();

        // Delete lengths are UTF-8 bytes; "é" is two of them.
        typeAfterText(u":né"_s);
        QVERIFY(pressKey(KEY_UP).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{u"delete -4 4"_s, u"commit née"_s}));

        typeAfterText(u"my ad"_s);
        QVERIFY(pressKey(KEY_UP).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests(), (QStringList{u"delete -5 5"_s, u"commit 1 Main Street"_s}));

        typeAfterText(u":da"_s);
        QVERIFY(pressKey(KEY_UP).isEmpty());
        QVERIFY(pressKey(KEY_TAB).isEmpty());
        QCOMPARE(context->textRequests().size(), 2);
        const QString commit = context->textRequests().at(1);
        QVERIFY2(commit.startsWith(u"commit Today is\n"_s) && !commit.contains(u"{{"_s), qPrintable(commit));
    }

    /*! A long press while the list is open replaces it with the diacritics overlay. */
    void testLongPressReplacesSuggestionList()
    {
        auto *context = m_inputMethod->context();
        openSuggestionList();
        sendKey(KEY_A, 2000);
        sendKey(KEY_1, 20);
        QTRY_COMPARE(context->textRequests(), (QStringList{u"delete -1 1"_s, u"commit á"_s}));
        QTRY_COMPARE(overlayHeight(), 0);
    }

    /*! A list built for one text field must never be applied to the next. */
    void testContextChangeDropsSuggestions()
    {
        openSuggestionList();
        QVERIFY(pressKey(KEY_DOWN).isEmpty());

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

        QTRY_COMPARE(overlayHeight(), 0);
        QCOMPARE(pressKey(KEY_TAB), passedThrough(KEY_TAB));
        QVERIFY(m_inputMethod->context()->textRequests().isEmpty());
    }

    void cleanupTestCase()
    {
        if (m_child) {
            if (m_child->state() != QProcess::NotRunning) {
                m_child->terminate();
                m_child->waitForFinished(2000);
            }
            m_child.reset();
        }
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

    /*! Send a surrounding-text update with a collapsed cursor and let the client process it. */
    void sendSurrounding(const QString &text, uint32_t cursor)
    {
        m_inputMethod->context()->sendSurroundingText(text, cursor, cursor);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(RUNNING_IN_CI ? 300 : 150);
    }

    /*! Press a key and answer at once with the text it produces, as a real client does. */
    void typeKey(int key, const QString &textAfterwards)
    {
        QSignalSpy keySpy(m_inputMethod->context(), &InputMethodContext::keyReceived);
        auto *keyboard = m_inputMethod->context()->keyboard();
        keyboard->sendKey(key, WL_KEYBOARD_KEY_STATE_PRESSED);
        wl_display_flush_clients(m_compositor->display());
        QTRY_VERIFY(!keySpy.isEmpty());

        const uint32_t cursor = textAfterwards.toUtf8().size();
        m_inputMethod->context()->sendSurroundingText(textAfterwards, cursor, cursor);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(30);

        keyboard->sendKey(key, WL_KEYBOARD_KEY_STATE_RELEASED);
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(RUNNING_IN_CI ? 200 : 100);
    }

    /*! Type the given characters one at a time after "ok ". */
    void typeAfterText(const QString &typed)
    {
        // Moving to unrelated text closes any list left over and ends any Escape.
        static int generation = 0;
        const QString unrelated = QStringLiteral("reset %1 ").arg(++generation);
        sendSurrounding(unrelated, unrelated.toUtf8().size());

        for (int i = 0; i <= typed.size(); ++i) {
            const QString text = QStringLiteral("ok ") + typed.left(i);
            sendSurrounding(text, text.toUtf8().size());
        }
        m_inputMethod->context()->clearTextRequests();
    }

    /*! Open the Suggestion list for ":hello" and ":help". */
    void openSuggestionList()
    {
        typeAfterText(QStringLiteral(":he"));
    }

    /*! Height of the overlay panel's content, or 0 while no overlay is shown. */
    int overlayHeight() const
    {
        auto *surface = m_inputPanel->overlaySurface();
        if (!surface || !surface->hasContent()) {
            return 0;
        }
        const QSize destinationSize = surface->destinationSize();
        return (destinationSize.isEmpty() ? surface->bufferSize() : destinationSize).height();
    }

    /*! Tap the overlay panel, horizontally centered, at the given fraction of its height. */
    void tapOverlay(double heightFraction)
    {
        auto *surface = m_inputPanel->overlaySurface();
        QVERIFY(surface);
        const QSize size = surface->destinationSize().isEmpty() ? surface->bufferSize() : surface->destinationSize();
        const QPointF position(size.width() / 2.0, size.height() * heightFraction);

        constexpr int touchId = 0;
        m_seat->sendTouchPointPressed(surface, touchId, position);
        m_seat->sendTouchFrameEvent(surface->client());
        wl_display_flush_clients(m_compositor->display());
        QTest::qWait(50);
        m_seat->sendTouchPointReleased(surface, touchId, position);
        m_seat->sendTouchFrameEvent(surface->client());
        wl_display_flush_clients(m_compositor->display());
    }

    /*! Press and release a key, and return the keys the client was sent, in order, as "key:state". */
    QStringList pressKey(int key)
    {
        QSignalSpy keySpy(m_inputMethod->context(), &InputMethodContext::keyReceived);
        sendKey(key, 20);
        QTest::qWait(RUNNING_IN_CI ? 200 : 80);
        QStringList forwarded;
        for (const auto &args : keySpy) {
            forwarded.append(QStringLiteral("%1:%2").arg(args.at(0).toUInt()).arg(args.at(1).toUInt()));
        }
        return forwarded;
    }

    QStringList passedThrough(int key)
    {
        return {QStringLiteral("%1:%2").arg(key).arg(WL_KEYBOARD_KEY_STATE_PRESSED), QStringLiteral("%1:%2").arg(key).arg(WL_KEYBOARD_KEY_STATE_RELEASED)};
    }

    QTemporaryDir m_runtimeDir;
    QTemporaryDir m_home;
    QString m_socketPath;

    std::unique_ptr<QWaylandCompositor> m_compositor;
    std::unique_ptr<QWindow> m_outputWindow;
    std::unique_ptr<QWaylandOutput> m_output;
    QWaylandSeat *m_seat = nullptr;
    std::unique_ptr<QWaylandXdgShell> m_xdgShell;
    std::unique_ptr<InputMethodV1> m_inputMethod;
    std::unique_ptr<InputPanelV1> m_inputPanel;
    std::unique_ptr<QProcess> m_child;
};

QTEST_MAIN(MockInputMethodCompositorTest)

#include "mockinputmethodcompositor.moc"
