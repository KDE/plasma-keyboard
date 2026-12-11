/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include <QObject>
#include <qqmlintegration.h>

class CompositorState : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool screenLockedStateAvailable READ screenLockedStateAvailable NOTIFY screenLockedStateAvailableChanged)
    Q_PROPERTY(bool screenLocked READ screenLocked NOTIFY screenLockedChanged)
    Q_PROPERTY(bool virtualKeyboardStateAvailable READ virtualKeyboardStateAvailable NOTIFY virtualKeyboardStateAvailableChanged)
    Q_PROPERTY(bool virtualKeyboardVisible READ virtualKeyboardVisible NOTIFY virtualKeyboardVisibleChanged)

public:
    explicit CompositorState(QObject *parent = nullptr);

    bool screenLockedStateAvailable() const;
    bool screenLocked() const;
    bool virtualKeyboardStateAvailable() const;
    bool virtualKeyboardVisible() const;

Q_SIGNALS:
    void screenLockedStateAvailableChanged();
    void screenLockedChanged();
    void virtualKeyboardStateAvailableChanged();
    void virtualKeyboardVisibleChanged();

private Q_SLOTS:
    void setScreenLocked(bool locked);
    void updateVirtualKeyboardVisible();

private:
    void fetchScreenLocked();
    void setScreenLockedStateAvailable(bool available);

    bool m_screenLockedStateAvailable = false;
    bool m_screenLocked = false;
    bool m_virtualKeyboardStateAvailable = false;
    bool m_virtualKeyboardVisible = false;
};
