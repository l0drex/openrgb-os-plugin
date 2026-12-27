// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDBusConnection>
#include <QVariantMap>

#include "platform/GameModeSource.h"

/// Reads the state of Feral GameMode from org.freedesktop.portal.GameMode.
class PortalGameModeSource : public GameModeSource
{
    Q_OBJECT

public:
    explicit PortalGameModeSource(QObject* parent = nullptr);

    void start() override;

private slots:
    void onPropertiesChanged(const QString& interface, const QVariantMap& changed);

private:
    void read();

    QDBusConnection m_bus;
    /// Incremented whenever a pending read becomes outdated.
    unsigned int    m_generation = 0;
};
