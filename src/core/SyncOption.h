// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <nlohmann/json.hpp>

class QWidget;

/// One way of syncing the RGB devices with the system.
///
/// Subclasses are listed in options/SyncOptions.cpp. All calls happen on the GUI thread.
class SyncOption : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    /// Key under which the settings are stored. Must never change.
    virtual QString         id() const                                  = 0;
    virtual QString         title() const                               = 0;

    virtual nlohmann::json  settings() const                            = 0;
    /// Called once, before start(). Must tolerate missing or malformed values.
    virtual void            setSettings(const nlohmann::json& settings) = 0;

    /// Start following the system.
    virtual void            start()                                     = 0;

    /// Create the settings UI. The caller owns the widget and deletes it before the option.
    virtual QWidget*        createWidget()                              = 0;

    /// The list of OpenRGB profiles may have changed.
    virtual void            profilesChanged() {}

    /// Another option has loaded a profile, which replaced everything shown on the devices.
    virtual void            profileLoaded() {}

    /// Devices were added or removed. After a full rescan, OpenRGB has also loaded its startup
    /// profile again.
    virtual void            devicesChanged(bool rescanned) { Q_UNUSED(rescanned) }

signals:
    /// The user changed something that needs to be saved.
    void settingsChanged();
};
