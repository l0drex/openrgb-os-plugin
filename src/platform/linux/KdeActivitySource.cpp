// SPDX-License-Identifier: GPL-2.0-or-later

#include "KdeActivitySource.h"

#include <memory>

#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>

namespace
{
    const QString SERVICE   = QStringLiteral("org.kde.ActivityManager");
    const QString PATH      = QStringLiteral("/ActivityManager/Activities");
    const QString INTERFACE = QStringLiteral("org.kde.ActivityManager.Activities");
}

KdeActivitySource::KdeActivitySource(QObject* parent)
    : ActivitySource(parent)
    , m_bus(QDBusConnection::sessionBus())
{
}

void KdeActivitySource::start()
{
    // Subscribe before reading, so that no change is missed in between
    m_bus.connect(SERVICE, PATH, INTERFACE, QStringLiteral("CurrentActivityChanged"),
                  this, SLOT(onCurrentActivityChanged(QString)));

    for(const char* signal : {"ActivityAdded", "ActivityRemoved", "ActivityNameChanged"})
    {
        m_bus.connect(SERVICE, PATH, INTERFACE, QLatin1String(signal), this, SLOT(readActivities()));
    }

    // The activity manager may start later than OpenRGB
    QDBusServiceWatcher* watcher = new QDBusServiceWatcher(SERVICE, m_bus,
                                                           QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this]()
    {
        readActivities();
        readCurrent();
    });

    readActivities();
    readCurrent();
}

void KdeActivitySource::onCurrentActivityChanged(const QString& id)
{
    // Newer than whatever a pending read is going to return
    m_currentGeneration++;
    setCurrent(id);
}

void KdeActivitySource::readCurrent()
{
    const unsigned int generation = ++m_currentGeneration;

    call(QStringLiteral("CurrentActivity"), {}, [this, generation](const QDBusMessage& reply)
    {
        if(generation == m_currentGeneration && reply.type() == QDBusMessage::ReplyMessage)
        {
            setCurrent(reply.arguments().value(0).toString());
        }
    });
}

void KdeActivitySource::readActivities()
{
    const unsigned int generation = ++m_activitiesGeneration;

    call(QStringLiteral("ListActivities"), {}, [this, generation](const QDBusMessage& reply)
    {
        if(generation == m_activitiesGeneration && reply.type() == QDBusMessage::ReplyMessage)
        {
            readNames(reply.arguments().value(0).toStringList());
        }
    });
}

void KdeActivitySource::readNames(const QStringList& ids)
{
    // ListActivitiesWithInformation would need only one call, but the signature that it declares is
    // not the one that it sends
    struct Pending
    {
        std::vector<Activity>   activities;
        std::size_t             missing;
    };

    const unsigned int              generation  = m_activitiesGeneration;
    const std::shared_ptr<Pending>  pending     = std::make_shared<Pending>();

    for(const QString& id : ids)
    {
        pending->activities.push_back({id, id});
    }

    pending->missing = pending->activities.size();

    if(pending->missing == 0)
    {
        setActivities({});
        return;
    }

    for(std::size_t i = 0; i < pending->activities.size(); i++)
    {
        call(QStringLiteral("ActivityName"), {pending->activities[i].id}, [this, generation, pending, i](const QDBusMessage& reply)
        {
            const QString name = reply.arguments().value(0).toString();

            if(reply.type() == QDBusMessage::ReplyMessage && !name.isEmpty())
            {
                pending->activities[i].name = name;
            }

            if(--pending->missing == 0 && generation == m_activitiesGeneration)
            {
                setActivities(pending->activities);
            }
        });
    }
}

void KdeActivitySource::call(const QString& method, const QVariantList& arguments,
                             std::function<void(const QDBusMessage&)> handler)
{
    QDBusMessage message = QDBusMessage::createMethodCall(SERVICE, PATH, INTERFACE, method);
    message.setArguments(arguments);
    // Other desktops may have it installed, but do not use it
    message.setAutoStartService(false);

    QDBusPendingCallWatcher* watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message), this);

    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, handler]()
    {
        watcher->deleteLater();
        handler(watcher->reply());
    });
}
