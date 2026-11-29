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

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QSignalSpy>
#include <QtTest>

// maliit-server's org.maliit.OnScreenKeyboard1, on a connection of its own
class FakeKeyboard : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.maliit.OnScreenKeyboard1")
    Q_PROPERTY(bool Visible READ visible)
    Q_PROPERTY(bool Forced READ forced)

public:
    bool visible() const { return m_visible; }
    bool forced() const { return m_forced; }

    void setState(bool visible, bool forced)
    {
        m_visible = visible;
        m_forced = forced;
        Q_EMIT StateChanged(visible, forced);
    }

    QStringList calls;
    bool showResult = true;

public Q_SLOTS:
    Q_SCRIPTABLE bool Show() { calls << QStringLiteral("Show"); return showResult; }
    Q_SCRIPTABLE void Hide() { calls << QStringLiteral("Hide"); }
    Q_SCRIPTABLE void Toggle() { calls << QStringLiteral("Toggle"); }

Q_SIGNALS:
    Q_SCRIPTABLE void StateChanged(bool visible, bool forced);

private:
    bool m_visible = false;
    bool m_forced = false;
};

class OnScreenKeyboardTest : public QObject
{
    Q_OBJECT

private:
    QDBusConnection serverBus() { return QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("fake-maliit")); }

    void offer(FakeKeyboard *fake)
    {
        QDBusConnection bus = serverBus();
        QVERIFY(bus.registerObject(QStringLiteral("/org/maliit/OnScreenKeyboard"), fake,
                                   QDBusConnection::ExportScriptableContents | QDBusConnection::ExportAllProperties));
        QVERIFY(bus.registerService(QStringLiteral("org.maliit.OnScreenKeyboard")));
    }

    void withdraw()
    {
        QDBusConnection bus = serverBus();
        bus.unregisterService(QStringLiteral("org.maliit.OnScreenKeyboard"));
        bus.unregisterObject(QStringLiteral("/org/maliit/OnScreenKeyboard"));
    }

private Q_SLOTS:
    void cleanup()
    {
        withdraw();
    }

    void testUnavailableWithoutMaliit()
    {
        OnScreenKeyboard keyboard;
        QCOMPARE(keyboard.available(), false);
        keyboard.show();
        QCOMPARE(keyboard.requested(), false);
    }

    void testShowRequestAndClose()
    {
        FakeKeyboard fake;
        OnScreenKeyboard keyboard;
        offer(&fake);
        QTRY_COMPARE(keyboard.available(), true);

        keyboard.show();
        QCOMPARE(keyboard.requested(), true);
        QTRY_COMPARE(fake.calls, QStringList{QStringLiteral("Show")});

        // maliit takes the keyboard up for a window without a text field
        fake.setState(false, true);
        QTRY_COMPARE(keyboard.forced(), true);
        QCOMPARE(keyboard.requested(), true);
        fake.setState(true, true);
        QTRY_COMPARE(keyboard.visible(), true);
        QCOMPARE(keyboard.requested(), true);

        // The user puts it away with its own hide key
        fake.setState(false, false);
        QTRY_COMPARE(keyboard.visible(), false);
        QCOMPARE(keyboard.forced(), false);
        QCOMPARE(keyboard.requested(), false);
    }

    void testToggleHides()
    {
        FakeKeyboard fake;
        OnScreenKeyboard keyboard;
        offer(&fake);
        QTRY_COMPARE(keyboard.available(), true);

        keyboard.toggle();
        QCOMPARE(keyboard.requested(), true);
        keyboard.toggle();
        QCOMPARE(keyboard.requested(), false);
        QTRY_COMPARE(fake.calls, (QStringList{QStringLiteral("Show"), QStringLiteral("Hide")}));
    }

    void testShowRefused()
    {
        FakeKeyboard fake;
        fake.showResult = false;
        OnScreenKeyboard keyboard;
        offer(&fake);
        QTRY_COMPARE(keyboard.available(), true);

        keyboard.show();
        QCOMPARE(keyboard.requested(), true);
        QTRY_COMPARE(keyboard.requested(), false);
    }

    void testStateReadAtStartAndMaliitGoingAway()
    {
        FakeKeyboard fake;
        fake.setState(true, true);
        offer(&fake);
        OnScreenKeyboard keyboard;
        QCOMPARE(keyboard.available(), true);
        QTRY_COMPARE(keyboard.visible(), true);
        QCOMPARE(keyboard.forced(), true);

        withdraw();
        QTRY_COMPARE(keyboard.available(), false);
        QCOMPARE(keyboard.visible(), false);
        QCOMPARE(keyboard.forced(), false);
    }
};

QTEST_GUILESS_MAIN(OnScreenKeyboardTest)
#include "OnScreenKeyboardTest.moc"
