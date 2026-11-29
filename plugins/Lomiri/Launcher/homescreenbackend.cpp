/*
 * Copyright (C) 2026 lexia lim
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

#include "homescreenmodel.h"
#include "gsettings.h"
#include "ualwrapper.h"
#include "xdgwatcher.h"

#include <QGSettings>

namespace {

const QByteArray schema = QByteArrayLiteral("com.lomiri.Shell.HomeScreen");

/* The home screen's settings in com.lomiri.Shell.HomeScreen, the launcher's
 * pinned apps as the first home screen, app names and icons from
 * lomiri-app-launch, installed and removed apps from the XDG directories (as
 * the drawer learns them). Without the schema (a build without it installed)
 * the layout lives in memory only. */
class GSettingsHomeScreenBackend: public HomeScreenBackend
{
public:
    explicit GSettingsHomeScreenBackend(QObject *parent)
        : HomeScreenBackend(parent),
          m_settings(QGSettings::isSchemaInstalled(schema) ? new QGSettings(schema, QByteArray(), this) : nullptr),
          m_launcher(new GSettings(this)),
          m_xdg(new XdgWatcher(this))
    {
        if (m_settings) {
            m_layout = m_settings->get(QStringLiteral("layout")).toString();
            connect(m_settings, &QGSettings::changed, this, [this](const QString &key) {
                if (key == QLatin1String("layout")) {
                    const QString layout = m_settings->get(QStringLiteral("layout")).toString();
                    if (layout != m_layout) {
                        m_layout = layout;
                        Q_EMIT layoutChangedExternally();
                    }
                } else if (key == QLatin1String("enabled") || key == QLatin1String("addNewApps")) {
                    Q_EMIT settingsChanged();
                }
            });
        }
        connect(m_xdg, &XdgWatcher::appAdded, this, &HomeScreenBackend::appAdded, Qt::QueuedConnection);
        connect(m_xdg, &XdgWatcher::appRemoved, this, &HomeScreenBackend::appRemoved, Qt::QueuedConnection);
        connect(m_xdg, &XdgWatcher::appInfoChanged, this, &HomeScreenBackend::appInfoChanged, Qt::QueuedConnection);
    }

    bool enabled() const override
    {
        return m_settings ? m_settings->get(QStringLiteral("enabled")).toBool() : true;
    }

    bool addNewApps() const override
    {
        return m_settings ? m_settings->get(QStringLiteral("addNewApps")).toBool() : false;
    }

    QString layout() const override
    {
        return m_layout;
    }

    void setLayout(const QString &json) override
    {
        m_layout = json;
        if (m_settings)
            m_settings->set(QStringLiteral("layout"), json);
    }

    bool initialized() const override
    {
        return m_settings ? m_settings->get(QStringLiteral("initialized")).toBool() : m_initialized;
    }

    void setInitialized() override
    {
        m_initialized = true;
        if (m_settings)
            m_settings->set(QStringLiteral("initialized"), true);
    }

    QStringList defaultApps() const override
    {
        return m_launcher->storedApplications();
    }

    bool appInfo(const QString &appId, QString *name, QString *icon) const override
    {
        const UalWrapper::AppInfo info = UalWrapper::getApplicationInfo(appId);
        if (!info.valid)
            return false;
        if (name)
            *name = info.name;
        if (icon)
            *icon = info.icon;
        return true;
    }

private:
    QGSettings *m_settings;
    GSettings *m_launcher;
    XdgWatcher *m_xdg;
    QString m_layout;
    bool m_initialized = false;
};

} // namespace

HomeScreenBackend *createHomeScreenBackend(QObject *parent)
{
    return new GSettingsHomeScreenBackend(parent);
}
