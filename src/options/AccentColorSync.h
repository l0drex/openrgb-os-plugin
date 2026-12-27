// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>
#include <set>
#include <vector>

#include <QPointer>

#include "core/RGBActions.h"
#include "core/SyncOption.h"
#include "platform/AccentColorSource.h"

class QLabel;
class QVBoxLayout;

/// Shows the accent color of the system on the selected devices.
class AccentColorSync : public SyncOption
{
    Q_OBJECT

public:
    /// source may be nullptr if the platform is not supported.
    AccentColorSync(RGBActions& actions, std::unique_ptr<AccentColorSource> source, QObject* parent = nullptr);

    QString         id() const override;
    QString         title() const override;
    nlohmann::json  settings() const override;
    void            setSettings(const nlohmann::json& settings) override;
    void            start() override;
    QWidget*        createWidget() override;
    void            profileLoaded() override;
    void            devicesChanged() override;

private:
    void            apply();
    void            updateStatus();
    void            updateDevices();

    RGBActions&                         m_actions;
    std::unique_ptr<AccentColorSource>  m_source;

    bool                    m_enabled = false;
    /// The IDs of devices that the user deselected, so that new devices are selected.
    std::set<QString>       m_excluded;

    QPointer<QLabel>        m_status;
    /// One checkbox for each of m_devices.
    QPointer<QVBoxLayout>   m_deviceList;
    std::vector<Device>     m_devices;
};
