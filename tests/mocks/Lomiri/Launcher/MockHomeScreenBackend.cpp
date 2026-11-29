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

#include <paths.h>

namespace {

/* The home screen's backend in the QML tests: the layout in memory, an empty
 * first home screen, every app id "installed" with its id as name. */
class MockHomeScreenBackend: public HomeScreenBackend
{
public:
    using HomeScreenBackend::HomeScreenBackend;

    bool enabled() const override { return true; }
    bool addNewApps() const override { return false; }
    QString layout() const override { return m_layout; }
    void setLayout(const QString &json) override { m_layout = json; }
    bool initialized() const override { return true; }
    void setInitialized() override {}
    QStringList defaultApps() const override { return {}; }
    bool appInfo(const QString &appId, QString *name, QString *icon) const override
    {
        if (appId.isEmpty())
            return false;
        if (name)
            *name = appId;
        if (icon)
            *icon = testDataDir() + QStringLiteral("/graphics/applicationIcons/dash@18.png");
        return true;
    }

private:
    QString m_layout;
};

} // namespace

HomeScreenBackend *createHomeScreenBackend(QObject *parent)
{
    return new MockHomeScreenBackend(parent);
}
