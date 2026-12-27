// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDBusConnection>
#include <QDBusVariant>
#include <QObject>
#include <QVariant>

/// Follows one key of the org.freedesktop.appearance namespace of org.freedesktop.portal.Settings.
class PortalSetting : public QObject
{
    Q_OBJECT

public:
    explicit PortalSetting(const QString& key, QObject* parent = nullptr);

    /// Read the value and begin watching it.
    void start();

signals:
    /// The value was read or has changed. May repeat the same value.
    void received(const QVariant& value);

private slots:
    void onSettingChanged(const QString& nameSpace, const QString& key, const QDBusVariant& value);

private:
    void read(const QString& method);
    void publish(QVariant value);

    QString         m_key;
    QDBusConnection m_bus;
    /// Incremented whenever a pending read becomes outdated.
    unsigned int    m_generation = 0;
};
