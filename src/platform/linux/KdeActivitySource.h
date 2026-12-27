// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <functional>

#include <QDBusConnection>
#include <QDBusMessage>

#include "platform/ActivitySource.h"

/// Follows the activities of KDE Plasma. There is no desktop portal for them.
class KdeActivitySource : public ActivitySource
{
    Q_OBJECT

public:
    explicit KdeActivitySource(QObject* parent = nullptr);

    void start() override;

private slots:
    void onCurrentActivityChanged(const QString& id);
    void readActivities();

private:
    void readCurrent();
    void readNames(const QStringList& ids);
    void call(const QString& method, const QVariantList& arguments, std::function<void(const QDBusMessage&)> handler);

    QDBusConnection m_bus;
    /// Incremented whenever a pending read becomes outdated.
    unsigned int    m_currentGeneration     = 0;
    unsigned int    m_activitiesGeneration  = 0;
};
