// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>

#include <QPointer>

#include "core/RGBActions.h"
#include "core/SyncOption.h"
#include "platform/AccentColorSource.h"

class QLabel;

/// Shows the accent color of the system on all devices.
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
    void            devicesChanged(bool rescanned) override;

private:
    void            apply();
    void            updateStatus();

    RGBActions&                         m_actions;
    std::unique_ptr<AccentColorSource>  m_source;

    bool                m_enabled = false;
    QPointer<QLabel>    m_status;
};
