// SPDX-License-Identifier: GPL-2.0-or-later

#include "tst_kdeactivities.h"

#include <map>

#include <QFloat16> // Qt 5 test headers need the complete type with recent compilers
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QSignalSpy>
#include <QTest>

#include "platform/linux/KdeActivitySource.h"

namespace
{
    const QString SERVICE   = "org.kde.ActivityManager";
    const QString PATH      = "/ActivityManager/Activities";
    const QString INTERFACE = "org.kde.ActivityManager.Activities";

    class FakeManager : public QDBusVirtualObject
    {
    public:
        FakeManager()
        {
            bus.registerVirtualObject(PATH, this);
            bus.registerService(SERVICE);
        }

        ~FakeManager() override
        {
            bus.unregisterService(SERVICE);
            bus.unregisterObject(PATH);
        }

        QString introspect(const QString&) const override { return QString(); }

        bool handleMessage(const QDBusMessage& message, const QDBusConnection& connection) override
        {
            QVariant result;

            if(message.member() == "CurrentActivity")
            {
                result = current;
            }
            else if(message.member() == "ListActivities")
            {
                QStringList ids;
                for(const auto& activity : activities)
                {
                    ids << activity.first;
                }
                result = ids;
            }
            else if(message.member() == "ActivityName")
            {
                result = activities[message.arguments().value(0).toString()];
            }
            else
            {
                return false;
            }

            connection.send(message.createReply(result));
            return true;
        }

        void emitSignal(const QString& name, const QVariantList& arguments)
        {
            QDBusMessage signal = QDBusMessage::createSignal(PATH, INTERFACE, name);
            signal.setArguments(arguments);
            bus.send(signal);
        }

        QDBusConnection             bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "activities");
        QString                     current = "a";
        std::map<QString, QString>  activities {{"a", "Home"}, {"b", ""}};
    };
}

void KdeActivitiesTest::readsAndFollows()
{
    const std::vector<Activity> unnamed {{"a", "Home"}, {"b", "b"}};
    const std::vector<Activity> named   {{"a", "Home"}, {"b", "Work"}};

    KdeActivitySource   source;
    QSignalSpy          current(&source, &ActivitySource::currentChanged);
    source.start();

    // Started after OpenRGB
    FakeManager manager;
    QTRY_COMPARE(source.current(), QString("a"));
    // Falls back to the ID
    QTRY_VERIFY(source.activities() == unnamed);

    manager.emitSignal("CurrentActivityChanged", {"b"});
    QTRY_COMPARE(source.current(), QString("b"));
    QCOMPARE(int(current.count()), 2);

    manager.activities["b"] = "Work";
    manager.emitSignal("ActivityNameChanged", {"b", "Work"});
    QTRY_VERIFY(source.activities() == named);

    manager.activities["c"] = "New";
    manager.emitSignal("ActivityAdded", {"c"});
    QTRY_COMPARE(int(source.activities().size()), 3);

    manager.activities.clear();
    manager.emitSignal("ActivityRemoved", {"c"});
    QTRY_VERIFY(source.activities().empty());
}

void KdeActivitiesTest::staysEmptyOnOtherDesktops()
{
    KdeActivitySource source;
    source.start();
    QTest::qWait(100);
    QVERIFY(source.activities().empty());
    QVERIFY(source.current().isEmpty());
}
