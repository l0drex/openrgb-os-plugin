// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QColor>
#include <QString>
#include <QStringList>
#include <vector>

struct Device
{
    QString id;     ///< Identifies the device across restarts
    QString name;

    bool operator==(const Device& other) const { return id == other.id && name == other.name; }
};

/// What a sync option may do to OpenRGB. Keeps the options independent of the plugin API.
class RGBActions
{
public:
    virtual ~RGBActions() = default;

    virtual QStringList profiles() const                    = 0;
    virtual bool        loadProfile(const QString& name)    = 0;

    virtual std::vector<Device> devices() const             = 0;
    /// Show a single color on the devices with the given IDs.
    virtual void        setColor(const QColor& color, const QStringList& devices) = 0;
};
