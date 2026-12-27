// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDBusConnection>
#include <QDBusVariant>

#include "platform/ColorSchemeSource.h"

/// Reads the color scheme from org.freedesktop.portal.Settings.
class PortalColorSchemeSource : public ColorSchemeSource
{
    Q_OBJECT

public:
    explicit PortalColorSchemeSource(const QDBusConnection& bus = QDBusConnection::sessionBus(),
                                     QObject* parent = nullptr);

    void start() override;

private slots:
    void onSettingChanged(const QString& nameSpace, const QString& key, const QDBusVariant& value);

private:
    void read(const QString& method);
    void update(QVariant value);

    QDBusConnection m_bus;
    /// Incremented whenever a pending read becomes outdated.
    unsigned int    m_generation = 0;
};
