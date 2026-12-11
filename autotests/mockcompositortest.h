// SPDX-FileCopyrightText: 2026 Aleix Pol <aleixpol@kde.org>
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "mockcompositor.h"

#include <QProcess>
#include <QTemporaryDir>
#include <QVariant>
#include <QWindow>
#include <QtTest/QTest>

#include <QtWaylandCompositor/QWaylandSeat>
#include <QtWaylandCompositor/QWaylandXdgShell>

// Base class for tests that run plasma-keyboard inside of a mock compositor
class MockCompositorTest : public QObject
{
    Q_OBJECT

protected:
    void startCompositor();
    void stopCompositor();

    // Drains pending Wayland events, so that they don't bleed into the next test
    void settle();

    bool hasPrivateDBus() const;
    void setScreenSaverAvailable(bool available);
    void changeSetting(const QString &key, const QVariant &value);

    void touchPress(QWaylandSurface *surface, const QPointF &position);
    void touchMove(QWaylandSurface *surface, const QPointF &position);
    void touchRelease(QWaylandSurface *surface, const QPointF &position);
    void tap(QWaylandSurface *surface, const QPointF &position);

    std::unique_ptr<QWaylandCompositor> m_compositor;
    std::unique_ptr<QWindow> m_outputWindow;
    std::unique_ptr<QWaylandOutput> m_output;
    QWaylandSeat *m_seat = nullptr;
    std::unique_ptr<QWaylandXdgShell> m_xdgShell;
    std::unique_ptr<InputMethodV1> m_inputMethod;
    std::unique_ptr<InputPanelV1> m_inputPanel;
    std::unique_ptr<LayerShellV1> m_layerShell;
    std::unique_ptr<QProcess> m_child;

    MockKWinVirtualKeyboard m_kwinVirtualKeyboard;
    MockScreenSaver m_screenSaver;

private:
    void startPrivateDBus();

    QTemporaryDir m_runtimeDir;
    QTemporaryDir m_home;
    QString m_socketPath;
    QProcess m_dbusDaemon;
    QString m_dbusAddress;
};
