// SPDX-License-Identifier: GPL-2.0-or-later

#include "tst_portal.h"

#include <QFloat16> // Qt 5 test headers need the complete type with recent compilers
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QSignalSpy>
#include <QRegularExpression>
#include <QTest>

#include "platform/linux/PortalGameModeSource.h"
#include "platform/linux/PortalSources.h"

namespace
{
    const QString SERVICE   = "org.freedesktop.portal.Desktop";
    const QString PATH      = "/org/freedesktop/portal/desktop";
    const QString INTERFACE = "org.freedesktop.portal.Settings";
    const QString GAME_MODE = "org.freedesktop.portal.GameMode";
    const QString PROPERTIES = "org.freedesktop.DBus.Properties";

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
            if(message.interface() == PROPERTIES && message.member() == "Get")
            {
                connection.send(message.createReply(QVariant::fromValue(QDBusVariant(gameMode))));
                return true;
            }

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
            const bool accent = message.arguments().value(1).toString() == "accent-color";
            QVariant result = QVariant::fromValue(QDBusVariant(accent ? color(1.0, 0.5, 0.0) : QVariant(value)));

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

        static QVariant color(double red, double green, double blue)
        {
            QDBusArgument argument;
            argument.beginStructure();
            argument << red << green << blue;
            argument.endStructure();
            return QVariant::fromValue(argument);
        }

        void change(const QString& nameSpace, const QString& key, const QVariant& newValue)
        {
            QDBusMessage signal = QDBusMessage::createSignal(PATH, INTERFACE, "SettingChanged");
            signal << nameSpace << key << QVariant::fromValue(QDBusVariant(newValue));
            bus.send(signal);
        }

        void changeProperty(const QString& interface, const QString& name, const QVariant& newValue)
        {
            QDBusMessage signal = QDBusMessage::createSignal(PATH, PROPERTIES, "PropertiesChanged");
            signal << interface << QVariantMap {{name, newValue}} << QStringList();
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
        bool                gameMode = false;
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

    portal.change("org.freedesktop.appearance", "contrast", 0u);
    portal.change("org.example", "color-scheme", 2u);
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
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Cannot read color-scheme"));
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

void PortalTest::readsAccentColor()
{
    FakePortal              portal(1);
    PortalAccentColorSource source;
    QSignalSpy              changed(&source, &AccentColorSource::changed);

    QVERIFY(!source.current().isValid());
    source.start();
    QTRY_COMPARE(source.current().name(), QString("#ff8000"));

    const auto change = [&portal](const QVariant& value)
    {
        portal.change("org.freedesktop.appearance", "accent-color", value);
    };

    change(FakePortal::color(1.0, 0.5, 0.0));
    change(FakePortal::color(0.0, 0.0, 1.0));
    QTRY_COMPARE(source.current().name(), QString("#0000ff"));
    QCOMPARE(int(changed.count()), 2);

    // Out of range means that there is no accent color
    change(FakePortal::color(-1.0, -1.0, -1.0));
    QTRY_VERIFY(!source.current().isValid());

    change(FakePortal::color(1.0, 1.0, 1.0));
    QTRY_VERIFY(source.current().isValid());
    change(QString("garbage"));
    QTRY_VERIFY(!source.current().isValid());
}

void PortalTest::followsGameMode()
{
    PortalGameModeSource    source;
    QSignalSpy              changed(&source, &GameModeSource::changed);

    {
        FakePortal portal(0);
        source.start();
        QVERIFY(!source.active().has_value());
        QTRY_COMPARE(source.active(), std::optional<bool>(false));

        portal.changeProperty("org.example", "Active", true);
        portal.changeProperty(GAME_MODE, "version", 5u);
        portal.changeProperty(GAME_MODE, "Active", false);
        portal.changeProperty(GAME_MODE, "Active", true);
        QTRY_COMPARE(source.active(), std::optional<bool>(true));
        QCOMPARE(int(changed.count()), 2);
    }

    // The game ended while the portal was restarting
    FakePortal restarted(0);
    QTRY_COMPARE(source.active(), std::optional<bool>(false));
}
