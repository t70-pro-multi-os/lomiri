/*
 * Copyright (C) 2026 UBports Foundation
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef ONSCREENKEYBOARD_H
#define ONSCREENKEYBOARD_H

#include <QDBusConnection>
#include <QObject>
#include <QVariantMap>

class QDBusPendingCallWatcher;
class QDBusServiceWatcher;

/**
 * The on-screen keyboard on request, for a window that never asks for it
 * (an X11 program, a game, a terminal): maliit-server's
 * org.maliit.OnScreenKeyboard1 interface. While shown on request without a
 * text field ("forced"), the keyboard types into the focused window as key
 * presses.
 */
class OnScreenKeyboard : public QObject
{
    Q_OBJECT

    //! maliit-server offers the interface
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    //! The keyboard is on screen, for a text field or on request
    Q_PROPERTY(bool visible READ visible NOTIFY visibleChanged)
    //! Shown on request without a text field: keys go out as key presses
    Q_PROPERTY(bool forced READ forced NOTIFY forcedChanged)
    //! Asked for with show() and not hidden since: the shell lets the keyboard
    //! on screen even with a hardware keyboard attached
    Q_PROPERTY(bool requested READ requested NOTIFY requestedChanged)

public:
    explicit OnScreenKeyboard(QObject *parent = nullptr);
    OnScreenKeyboard(const QDBusConnection &connection, QObject *parent = nullptr);

    bool available() const { return m_available; }
    bool visible() const { return m_visible; }
    bool forced() const { return m_forced; }
    bool requested() const { return m_requested; }

    Q_INVOKABLE void show();
    Q_INVOKABLE void hide();
    Q_INVOKABLE void toggle();

Q_SIGNALS:
    void availableChanged();
    void visibleChanged();
    void forcedChanged();
    void requestedChanged();

private Q_SLOTS:
    void onStateChanged(bool visible, bool forced);
    void onPropertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);
    void onServiceOwnerChanged(const QString &service, const QString &oldOwner, const QString &newOwner);

private:
    void init();
    void fetchState();
    void setAvailable(bool available);
    void setState(bool visible, bool forced);
    void setRequested(bool requested);
    void call(const QString &method);

    QDBusConnection m_connection;
    QDBusServiceWatcher *m_watcher = nullptr;
    bool m_available = false;
    bool m_visible = false;
    bool m_forced = false;
    bool m_requested = false;
    bool m_seenVisible = false; // the keyboard came up since show()
};

#endif // ONSCREENKEYBOARD_H
