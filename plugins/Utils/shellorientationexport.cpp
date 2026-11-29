/*
 * Copyright (C) 2026 lexia lim
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "shellorientationexport.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDebug>
#include <QVariantMap>

namespace {
const QString kPath = QStringLiteral("/com/lomiri/Shell/Orientation");
const QString kInterface = QStringLiteral("com.lomiri.Shell.Orientation");
}

ShellOrientationExport::ShellOrientationExport(QObject *parent)
    : QObject(parent)
{
    new ShellOrientationAdaptor(this);
    auto bus = QDBusConnection::sessionBus();
    m_registered = bus.registerObject(kPath, this);
    if (!m_registered) {
        qWarning() << "ShellOrientationExport: could not register" << kPath
                   << "(another instance has it)";
    }
}

ShellOrientationExport::~ShellOrientationExport()
{
    if (m_registered) {
        QDBusConnection::sessionBus().unregisterObject(kPath);
    }
}

void ShellOrientationExport::setAngle(int angle)
{
    angle = ((angle % 360) + 360) % 360;
    if (angle == m_angle) {
        return;
    }
    m_angle = angle;
    Q_EMIT angleChanged();
    publish(QStringLiteral("Angle"), m_angle);
}

void ShellOrientationExport::setNativeLandscape(bool nativeLandscape)
{
    if (nativeLandscape == m_nativeLandscape) {
        return;
    }
    m_nativeLandscape = nativeLandscape;
    Q_EMIT nativeLandscapeChanged();
    publish(QStringLiteral("NativeOrientation"), nativeOrientation());
}

void ShellOrientationExport::publish(const QString &property, const QVariant &value)
{
    if (!m_registered) {
        return;
    }
    QDBusMessage signal = QDBusMessage::createSignal(
        kPath, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"));
    QVariantMap changed;
    changed.insert(property, value);
    signal << kInterface << changed << QStringList();
    QDBusConnection::sessionBus().send(signal);
}

ShellOrientationAdaptor::ShellOrientationAdaptor(ShellOrientationExport *parent)
    : QDBusAbstractAdaptor(parent)
    , m_export(parent)
{
}

int ShellOrientationAdaptor::angle() const
{
    return m_export->angle();
}

QString ShellOrientationAdaptor::nativeOrientation() const
{
    return m_export->nativeOrientation();
}
