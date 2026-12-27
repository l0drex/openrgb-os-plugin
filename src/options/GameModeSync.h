// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>

#include <QPointer>

#include "core/RGBActions.h"
#include "core/SyncOption.h"
#include "platform/GameModeSource.h"

class ProfileBox;
class QLabel;

/// Wants one profile while the game mode is active, and optionally another one otherwise.
class GameModeSync : public SyncOption
{
    Q_OBJECT

public:
    /// source may be nullptr if the platform is not supported.
    GameModeSync(RGBActions& actions, std::unique_ptr<GameModeSource> source, QObject* parent = nullptr);

    QString         id() const override;
    QString         title() const override;
    nlohmann::json  settings() const override;
    void            setSettings(const nlohmann::json& settings) override;
    void            start() override;
    QWidget*        createWidget() override;
    void            profilesChanged() override;
    QString         wantedProfile() const override;

private:
    ProfileBox*     createProfileBox(QString& setting);
    void            updateStatus();

    RGBActions&                         m_actions;
    std::unique_ptr<GameModeSource>     m_source;

    bool                    m_enabled = false;
    QString                 m_activeProfile;
    QString                 m_inactiveProfile;

    QPointer<ProfileBox>    m_activeBox;
    QPointer<ProfileBox>    m_inactiveBox;
    QPointer<QLabel>        m_status;
};
