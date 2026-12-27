// SPDX-License-Identifier: GPL-2.0-or-later

#include "tst_portal.h"

#include <QFloat16> // Qt 5 test headers need the complete type with recent compilers
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QSignalSpy>
#include <QRegularExpression>
#include <QTest>

#include "platform/linux/PortalColorSchemeSource.h"

namespace
{
    const QString SERVICE   = "org.freedesktop.portal.Desktop";
    const QString PATH      = "/org/freedesktop/portal/desktop";
    const QString INTERFACE = "org.freedesktop.portal.Settings";

    class FakePortal : public QDBusVirtualObject
    {
    public:
        explicit FakePortal(uint value, bool old = false) : value(value), old(old)
        {
            bus.registerVirtualObject(PATH, this);
            bus.registerService(SERVICE);
        }

        ~FakePortal() override
        {
            bus.unregisterService(SERVICE);
            bus.unregisterObject(PATH);
        }

        QString introspect(const QString&) const override { return QString(); }

        bool handleMessage(const QDBusMessage& message, const QDBusConnection& connection) override
        {
            if(message.interface() != INTERFACE)
            {
                return false;
            }

            const bool readOne = message.member() == "ReadOne";

            if(readOne && old)
            {
                connection.send(message.createErrorReply(QDBusError::UnknownMethod, "No such method"));
                return true;
            }

            reads++;
            QVariant result = QVariant::fromValue(QDBusVariant(value));

            if(!readOne)
            {
                result = QVariant::fromValue(QDBusVariant(result));
            }

            if(delayed)
            {
                pending << message.createReply(result);
            }
            else
            {
                connection.send(message.createReply(result));
            }
            return true;
        }

        void change(const QString& nameSpace, const QString& key, uint newValue)
        {
            QDBusMessage signal = QDBusMessage::createSignal(PATH, INTERFACE, "SettingChanged");
            signal << nameSpace << key << QVariant::fromValue(QDBusVariant(newValue));
            bus.send(signal);
        }

        void change(uint newValue)
        {
            value = newValue;
            change("org.freedesktop.appearance", "color-scheme", newValue);
        }

        QDBusConnection     bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "portal");
        uint                value;
        bool                old;
        bool                delayed = false;
        int                 reads = 0;
        QList<QDBusMessage> pending;
    };
}

void PortalTest::initTestCase()
{
    QVERIFY2(QDBusConnection::sessionBus().isConnected(), "Run this test with dbus-run-session");
    QVERIFY2(!QDBusConnection::sessionBus().interface()->isServiceRegistered(SERVICE),
             "A real portal is running on this bus, see tests.pro for how to run this test");
}

void PortalTest::readsAndFollows()
{
    FakePortal              portal(1);
    PortalColorSchemeSource source;
    QSignalSpy              changed(&source, &ColorSchemeSource::changed);

    source.start();
    QCOMPARE(source.current(), ColorScheme::Unknown);
    QTRY_COMPARE(source.current(), ColorScheme::Dark);

    portal.change("org.freedesktop.appearance", "contrast", 0);
    portal.change("org.example", "color-scheme", 2);
    portal.change(1);
    portal.change(2);
    QTRY_COMPARE(source.current(), ColorScheme::Light);
    QCOMPARE(int(changed.count()), 2);

    portal.change(0);
    QTRY_COMPARE(source.current(), ColorScheme::NoPreference);
}

void PortalTest::fallsBackToRead()
{
    FakePortal              portal(2, true);
    PortalColorSchemeSource source;
    source.start();
    QTRY_COMPARE(source.current(), ColorScheme::Light);
}

void PortalTest::survivesMissingAndRestartedPortal()
{
    PortalColorSchemeSource source;
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Cannot read the color scheme"));
    source.start();
    QTest::qWait(200);
    QCOMPARE(source.current(), ColorScheme::Unknown);

    {
        FakePortal portal(1);
        QTRY_COMPARE(source.current(), ColorScheme::Dark);
    }

    FakePortal restarted(2);
    QTRY_COMPARE(source.current(), ColorScheme::Light);
}

void PortalTest::ignoresOutdatedRead()
{
    FakePortal portal(1);
    portal.delayed = true;

    PortalColorSchemeSource source;
    source.start();
    QTRY_COMPARE(int(portal.pending.size()), 1);

    portal.change(2);
    QTRY_COMPARE(source.current(), ColorScheme::Light);

    portal.bus.send(portal.pending.takeFirst());
    QTest::qWait(100);
    QCOMPARE(source.current(), ColorScheme::Light);
}
