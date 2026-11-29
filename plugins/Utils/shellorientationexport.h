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

#ifndef SHELLORIENTATIONEXPORT_H
#define SHELLORIENTATIONEXPORT_H

#include <QDBusAbstractAdaptor>
#include <QObject>
#include <QString>

/* The shell's orientation on the session bus, for clients that draw for a
 * device orientation of their own: Waydroid's Android takes its window, as it
 * stands, for the device's natural orientation, while its cameras and sensors
 * report against the device's real one.
 *
 * Object /com/lomiri/Shell/Orientation, interface com.lomiri.Shell.Orientation:
 *   Angle (i)              the shell's rotation against the screen's native
 *                          orientation, 0, 90, 180 or 270 (QScreen::angleBetween,
 *                          what OrientedShell turns the shell by)
 *   NativeOrientation (s)  "landscape" or "portrait", the screen's own
 * with org.freedesktop.DBus.Properties.PropertiesChanged when they change.
 * QML sets them (OrientedShell); only the first instance publishes. */
class ShellOrientationExport : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int angle READ angle WRITE setAngle NOTIFY angleChanged)
    Q_PROPERTY(bool nativeLandscape READ nativeLandscape WRITE setNativeLandscape NOTIFY nativeLandscapeChanged)

public:
    explicit ShellOrientationExport(QObject *parent = nullptr);
    ~ShellOrientationExport() override;

    int angle() const { return m_angle; }
    void setAngle(int angle);
    bool nativeLandscape() const { return m_nativeLandscape; }
    void setNativeLandscape(bool nativeLandscape);
    QString nativeOrientation() const { return m_nativeLandscape ? QStringLiteral("landscape") : QStringLiteral("portrait"); }

Q_SIGNALS:
    void angleChanged();
    void nativeLandscapeChanged();

private:
    void publish(const QString &property, const QVariant &value);

    int m_angle = 0;
    bool m_nativeLandscape = false;
    bool m_registered = false;
};

class ShellOrientationAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.lomiri.Shell.Orientation")
    Q_PROPERTY(int Angle READ angle)
    Q_PROPERTY(QString NativeOrientation READ nativeOrientation)

public:
    explicit ShellOrientationAdaptor(ShellOrientationExport *parent);
    int angle() const;
    QString nativeOrientation() const;

private:
    ShellOrientationExport *m_export;
};

#endif // SHELLORIENTATIONEXPORT_H
