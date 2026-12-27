// SPDX-License-Identifier: GPL-2.0-or-later

#include "PortalSetting.h"

#include <QDBusError>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>

namespace
{
    const QString SERVICE       = QStringLiteral("org.freedesktop.portal.Desktop");
    const QString PATH          = QStringLiteral("/org/freedesktop/portal/desktop");
    const QString INTERFACE     = QStringLiteral("org.freedesktop.portal.Settings");
    const QString NAMESPACE     = QStringLiteral("org.freedesktop.appearance");

    const QString READ_ONE      = QStringLiteral("ReadOne");
    /// Deprecated predecessor of ReadOne, for portals older than version 2 of the interface.
    const QString READ          = QStringLiteral("Read");
}

PortalSetting::PortalSetting(const QString& key, QObject* parent)
    : QObject(parent)
    , m_key(key)
    , m_bus(QDBusConnection::sessionBus())
{
}

void PortalSetting::start()
{
    // Subscribe before reading, so that no change is missed in between
    m_bus.connect(SERVICE, PATH, INTERFACE, QStringLiteral("SettingChanged"), {NAMESPACE, m_key},
                  QStringLiteral("ssv"), this, SLOT(onSettingChanged(QString,QString,QDBusVariant)));

    // The value may have changed while the portal was restarting
    QDBusServiceWatcher* watcher = new QDBusServiceWatcher(SERVICE, m_bus,
                                                           QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this]() { read(READ_ONE); });

    read(READ_ONE);
}

void PortalSetting::read(const QString& method)
{
    QDBusMessage call = QDBusMessage::createMethodCall(SERVICE, PATH, INTERFACE, method);
    call << NAMESPACE << m_key;

    const unsigned int          generation  = ++m_generation;
    QDBusPendingCallWatcher*    watcher     = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);

    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, method, generation]()
    {
        watcher->deleteLater();

        if(generation != m_generation)
        {
            return;
        }

        const QDBusPendingReply<QDBusVariant> reply = *watcher;

        if(!reply.isError())
        {
            publish(reply.value().variant());
        }
        else if(method == READ_ONE && reply.error().type() == QDBusError::UnknownMethod)
        {
            read(READ);
        }
        else
        {
            qWarning("[System Sync] Cannot read %s from the desktop portal: %s",
                     qPrintable(m_key), qPrintable(reply.error().message()));
        }
    });
}

void PortalSetting::onSettingChanged(const QString&, const QString&, const QDBusVariant& value)
{
    // Newer than whatever a pending read is going to return
    m_generation++;
    publish(value.variant());
}

void PortalSetting::publish(QVariant value)
{
    // Read wraps the value in a second variant
    while(value.userType() == qMetaTypeId<QDBusVariant>())
    {
        value = value.value<QDBusVariant>().variant();
    }

    emit received(value);
}
