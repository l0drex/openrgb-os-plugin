// SPDX-License-Identifier: GPL-2.0-or-later

#include "PortalColorSchemeSource.h"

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
    const QString KEY           = QStringLiteral("color-scheme");

    const QString READ_ONE      = QStringLiteral("ReadOne");
    /// Deprecated predecessor of ReadOne, for portals older than version 2 of the interface.
    const QString READ          = QStringLiteral("Read");
}

PortalColorSchemeSource::PortalColorSchemeSource(const QDBusConnection& bus, QObject* parent)
    : ColorSchemeSource(parent)
    , m_bus(bus)
{
}

void PortalColorSchemeSource::start()
{
    // Subscribe before reading, so that no change is missed in between
    m_bus.connect(SERVICE, PATH, INTERFACE, QStringLiteral("SettingChanged"), {NAMESPACE, KEY},
                  QStringLiteral("ssv"), this, SLOT(onSettingChanged(QString,QString,QDBusVariant)));

    // The value may have changed while the portal was restarting
    QDBusServiceWatcher* watcher = new QDBusServiceWatcher(SERVICE, m_bus,
                                                           QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this]() { read(READ_ONE); });

    read(READ_ONE);
}

void PortalColorSchemeSource::read(const QString& method)
{
    QDBusMessage call = QDBusMessage::createMethodCall(SERVICE, PATH, INTERFACE, method);
    call << NAMESPACE << KEY;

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
            update(reply.value().variant());
        }
        else if(method == READ_ONE && reply.error().type() == QDBusError::UnknownMethod)
        {
            read(READ);
        }
        else
        {
            qWarning("[System Sync] Cannot read the color scheme from the desktop portal: %s",
                     qPrintable(reply.error().message()));
        }
    });
}

void PortalColorSchemeSource::onSettingChanged(const QString&, const QString&, const QDBusVariant& value)
{
    // Newer than whatever a pending read is going to return
    m_generation++;
    update(value.variant());
}

void PortalColorSchemeSource::update(QVariant value)
{
    // Read wraps the value in a second variant
    while(value.userType() == qMetaTypeId<QDBusVariant>())
    {
        value = value.value<QDBusVariant>().variant();
    }

    // The specification says to treat unknown values as "no preference"
    switch(value.toUInt())
    {
        case 1:     setCurrent(ColorScheme::Dark);          break;
        case 2:     setCurrent(ColorScheme::Light);         break;
        default:    setCurrent(ColorScheme::NoPreference);  break;
    }
}
