/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "compositorstate.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>

using namespace Qt::StringLiterals;

static const QString SCREENSAVER_SERVICE = u"org.freedesktop.ScreenSaver"_s;
static const QString SCREENSAVER_PATH = u"/ScreenSaver"_s;
static const QString SCREENSAVER_INTERFACE = u"org.freedesktop.ScreenSaver"_s;

static const QString KWIN_SERVICE = u"org.kde.KWin"_s;
static const QString KWIN_VIRTUALKEYBOARD_PATH = u"/VirtualKeyboard"_s;
static const QString KWIN_VIRTUALKEYBOARD_INTERFACE = u"org.kde.kwin.VirtualKeyboard"_s;

CompositorState::CompositorState(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();

    // Without the service we can't tell if the screen is locked, so assume that it is
    auto *screenSaverWatcher =
        new QDBusServiceWatcher(SCREENSAVER_SERVICE, bus, QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration, this);
    connect(screenSaverWatcher, &QDBusServiceWatcher::serviceRegistered, this, &CompositorState::fetchScreenLocked);
    connect(screenSaverWatcher, &QDBusServiceWatcher::serviceUnregistered, this, [this]() {
        setScreenLocked(true);
    });
    bus.connect(SCREENSAVER_SERVICE, SCREENSAVER_PATH, SCREENSAVER_INTERFACE, u"ActiveChanged"_s, this, SLOT(setScreenLocked(bool)));
    fetchScreenLocked();

    bus.connect(KWIN_SERVICE, KWIN_VIRTUALKEYBOARD_PATH, KWIN_VIRTUALKEYBOARD_INTERFACE, u"visibleChanged"_s, this, SLOT(updateVirtualKeyboardVisible()));
    updateVirtualKeyboardVisible();
}

bool CompositorState::screenLocked() const
{
    return m_screenLocked;
}

bool CompositorState::virtualKeyboardStateAvailable() const
{
    return m_virtualKeyboardStateAvailable;
}

bool CompositorState::virtualKeyboardVisible() const
{
    return m_virtualKeyboardVisible;
}

void CompositorState::setScreenLocked(bool locked)
{
    if (m_screenLocked == locked) {
        return;
    }

    m_screenLocked = locked;
    Q_EMIT screenLockedChanged();
}

void CompositorState::fetchScreenLocked()
{
    const QDBusMessage message = QDBusMessage::createMethodCall(SCREENSAVER_SERVICE, SCREENSAVER_PATH, SCREENSAVER_INTERFACE, u"GetActive"_s);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *watcher) {
        const QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();

        setScreenLocked(reply.isError() || reply.value());
    });
}

void CompositorState::updateVirtualKeyboardVisible()
{
    QDBusMessage message = QDBusMessage::createMethodCall(KWIN_SERVICE, KWIN_VIRTUALKEYBOARD_PATH, u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
    message << KWIN_VIRTUALKEYBOARD_INTERFACE << u"visible"_s;

    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *watcher) {
        const QDBusPendingReply<QDBusVariant> reply = *watcher;
        watcher->deleteLater();

        const bool available = !reply.isError();
        const bool visible = available && reply.value().variant().toBool();

        if (m_virtualKeyboardStateAvailable != available) {
            m_virtualKeyboardStateAvailable = available;
            Q_EMIT virtualKeyboardStateAvailableChanged();
        }
        if (m_virtualKeyboardVisible != visible) {
            m_virtualKeyboardVisible = visible;
            Q_EMIT virtualKeyboardVisibleChanged();
        }
    });
}

#include "moc_compositorstate.cpp"
