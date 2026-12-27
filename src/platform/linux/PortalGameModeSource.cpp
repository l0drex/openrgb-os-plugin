// SPDX-License-Identifier: GPL-2.0-or-later

#include "PortalGameModeSource.h"

#include <QDBusError>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>

namespace
{
    const QString SERVICE       = QStringLiteral("org.freedesktop.portal.Desktop");
    const QString PATH          = QStringLiteral("/org/freedesktop/portal/desktop");
    const QString INTERFACE     = QStringLiteral("org.freedesktop.portal.GameMode");
    const QString PROPERTIES    = QStringLiteral("org.freedesktop.DBus.Properties");
    /// Whether any game is registered. Available since version 4 of the interface.
    const QString ACTIVE        = QStringLiteral("Active");
}

PortalGameModeSource::PortalGameModeSource(QObject* parent)
    : GameModeSource(parent)
    , m_bus(QDBusConnection::sessionBus())
{
}

void PortalGameModeSource::start()
{
    // Subscribe before reading, so that no change is missed in between
    m_bus.connect(SERVICE, PATH, PROPERTIES, QStringLiteral("PropertiesChanged"), {INTERFACE},
                  QStringLiteral("sa{sv}as"), this, SLOT(onPropertiesChanged(QString,QVariantMap)));

    // The value may have changed while the portal was restarting
    QDBusServiceWatcher* watcher = new QDBusServiceWatcher(SERVICE, m_bus,
                                                           QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, &PortalGameModeSource::read);

    read();
}

void PortalGameModeSource::read()
{
    QDBusMessage call = QDBusMessage::createMethodCall(SERVICE, PATH, PROPERTIES, QStringLiteral("Get"));
    call << INTERFACE << ACTIVE;

    const unsigned int          generation  = ++m_generation;
    QDBusPendingCallWatcher*    watcher     = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);

    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, generation]()
    {
        watcher->deleteLater();

        if(generation != m_generation)
        {
            return;
        }

        const QDBusPendingReply<QDBusVariant> reply = *watcher;

        if(!reply.isError())
        {
            setActive(reply.value().variant().toBool());
        }
        else
        {
            qWarning("[System Sync] Cannot read the game mode from the desktop portal: %s",
                     qPrintable(reply.error().message()));
        }
    });
}

void PortalGameModeSource::onPropertiesChanged(const QString&, const QVariantMap& changed)
{
    const auto active = changed.find(ACTIVE);

    if(active != changed.end())
    {
        // Newer than whatever a pending read is going to return
        m_generation++;
        setActive(active->toBool());
    }
}
