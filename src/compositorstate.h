/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include <QObject>
#include <qqmlintegration.h>

/*!
 * Tracks the state of the compositor and lock screen over D-Bus, to know whether the floating window can be shown.
 *
 * The state is fetched asynchronously. Until it is known, the screen is assumed to be locked.
 */
class CompositorState : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool screenLocked READ screenLocked NOTIFY screenLockedChanged)
    Q_PROPERTY(bool virtualKeyboardStateAvailable READ virtualKeyboardStateAvailable NOTIFY virtualKeyboardStateAvailableChanged)
    Q_PROPERTY(bool virtualKeyboardVisible READ virtualKeyboardVisible NOTIFY virtualKeyboardVisibleChanged)

public:
    explicit CompositorState(QObject *parent = nullptr);

    /*!
     * Whether the screen is locked, or may be locked because the lock state is unknown.
     */
    bool screenLocked() const;

    /*!
     * Whether KWin reports the visibility of the virtual keyboard.
     */
    bool virtualKeyboardStateAvailable() const;

    /*!
     * Whether KWin is showing the virtual keyboard. This is \c false if the state is unavailable.
     */
    bool virtualKeyboardVisible() const;

Q_SIGNALS:
    void screenLockedChanged();
    void virtualKeyboardStateAvailableChanged();
    void virtualKeyboardVisibleChanged();

private Q_SLOTS:
    void setScreenLocked(bool locked);
    void updateVirtualKeyboardVisible();

private:
    void fetchScreenLocked();

    bool m_screenLocked = true;
    bool m_virtualKeyboardStateAvailable = false;
    bool m_virtualKeyboardVisible = false;
};
