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

#include "onscreenkeyboard.h"

#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>

namespace {
const QString Service = QStringLiteral("org.maliit.OnScreenKeyboard");
const QString Path = QStringLiteral("/org/maliit/OnScreenKeyboard");
const QString Interface = QStringLiteral("org.maliit.OnScreenKeyboard1");
const QString PropertiesInterface = QStringLiteral("org.freedesktop.DBus.Properties");
}

OnScreenKeyboard::OnScreenKeyboard(QObject *parent)
    : OnScreenKeyboard(QDBusConnection::sessionBus(), parent)
{
}

OnScreenKeyboard::OnScreenKeyboard(const QDBusConnection &connection, QObject *parent)
    : QObject(parent)
    , m_connection(connection)
{
    init();
}

void OnScreenKeyboard::init()
{
    if (!m_connection.isConnected())
        return;

    m_watcher = new QDBusServiceWatcher(Service, m_connection,
                                        QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged,
            this, &OnScreenKeyboard::onServiceOwnerChanged);

    m_connection.connect(Service, Path, Interface, QStringLiteral("StateChanged"),
                         this, SLOT(onStateChanged(bool,bool)));
    m_connection.connect(Service, Path, PropertiesInterface, QStringLiteral("PropertiesChanged"),
                         this, SLOT(onPropertiesChanged(QString,QVariantMap,QStringList)));

    if (m_connection.interface() && m_connection.interface()->isServiceRegistered(Service)) {
        setAvailable(true);
        fetchState();
    }
}

void OnScreenKeyboard::fetchState()
{
    QDBusMessage message = QDBusMessage::createMethodCall(Service, Path, PropertiesInterface,
                                                          QStringLiteral("GetAll"));
    message << Interface;
    auto *watcher = new QDBusPendingCallWatcher(m_connection.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        QDBusPendingReply<QVariantMap> reply = *w;
        w->deleteLater();
        if (reply.isError())
            return;
        const QVariantMap properties = reply.value();
        setState(properties.value(QStringLiteral("Visible"), m_visible).toBool(),
                 properties.value(QStringLiteral("Forced"), m_forced).toBool());
    });
}

void OnScreenKeyboard::onServiceOwnerChanged(const QString &, const QString &, const QString &newOwner)
{
    if (newOwner.isEmpty()) {
        // maliit-server went away: so did its keyboard.
        setAvailable(false);
        setState(false, false);
        setRequested(false);
    } else {
        setAvailable(true);
        fetchState();
    }
}

void OnScreenKeyboard::onStateChanged(bool visible, bool forced)
{
    setState(visible, forced);
}

void OnScreenKeyboard::onPropertiesChanged(const QString &interface, const QVariantMap &changed,
                                           const QStringList &)
{
    if (interface != Interface)
        return;
    setState(changed.value(QStringLiteral("Visible"), m_visible).toBool(),
             changed.value(QStringLiteral("Forced"), m_forced).toBool());
}

void OnScreenKeyboard::setAvailable(bool available)
{
    if (available == m_available)
        return;
    m_available = available;
    Q_EMIT availableChanged();
}

void OnScreenKeyboard::setState(bool visible, bool forced)
{
    if (m_requested) {
        // Once up, the keyboard going away (its hide key, a swipe down) ends the request.
        if (visible)
            m_seenVisible = true;
        else if (m_seenVisible)
            setRequested(false);
    }
    if (visible != m_visible) {
        m_visible = visible;
        Q_EMIT visibleChanged();
    }
    if (forced != m_forced) {
        m_forced = forced;
        Q_EMIT forcedChanged();
    }
}

void OnScreenKeyboard::setRequested(bool requested)
{
    if (!requested)
        m_seenVisible = false;
    if (requested == m_requested)
        return;
    m_requested = requested;
    Q_EMIT requestedChanged();
}

void OnScreenKeyboard::call(const QString &method)
{
    if (!m_available)
        return;
    QDBusMessage message = QDBusMessage::createMethodCall(Service, Path, Interface, method);
    if (method == QLatin1String("Show")) {
        auto *watcher = new QDBusPendingCallWatcher(m_connection.asyncCall(message), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
            QDBusPendingReply<bool> reply = *w;
            w->deleteLater();
            // No keyboard for this window after all (maliit cannot type into it).
            if (reply.isError() || !reply.value())
                setRequested(false);
        });
    } else {
        m_connection.asyncCall(message);
    }
}

void OnScreenKeyboard::show()
{
    if (!m_available)
        return;
    setRequested(true);
    m_seenVisible = m_visible;
    call(QStringLiteral("Show"));
}

void OnScreenKeyboard::hide()
{
    setRequested(false);
    call(QStringLiteral("Hide"));
}

void OnScreenKeyboard::toggle()
{
    if (m_requested || m_visible || m_forced)
        hide();
    else
        show();
}
