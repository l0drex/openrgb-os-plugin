// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <map>
#include <memory>

#include <QPointer>

#include "core/RGBActions.h"
#include "core/SyncOption.h"
#include "platform/ActivitySource.h"

class OptionBox;
class QLabel;

/// Wants a different profile for each activity of the desktop.
class ActivitySync : public SyncOption
{
    Q_OBJECT

public:
    /// source may be nullptr if the platform is not supported.
    ActivitySync(RGBActions& actions, std::unique_ptr<ActivitySource> source, QObject* parent = nullptr);

    QString         id() const override;
    QString         title() const override;
    nlohmann::json  settings() const override;
    void            setSettings(const nlohmann::json& settings) override;
    void            start() override;
    QWidget*        createWidget() override;
    void            profilesChanged() override;
    QString         wantedProfile() const override;

private:
    QString         profileOf(const QString& activity) const;
    void            updateWidget();
    void            updateStatus();

    RGBActions&                         m_actions;
    std::unique_ptr<ActivitySource>     m_source;

    bool                        m_enabled = false;
    /// Profiles by the ID of the activity. May contain activities that do not exist (yet).
    std::map<QString, QString>  m_profiles;

    QPointer<OptionBox>         m_group;
    /// One row for each activity. Replaced when the activities change.
    QPointer<QWidget>           m_rows;
    QPointer<QLabel>            m_status;
};
