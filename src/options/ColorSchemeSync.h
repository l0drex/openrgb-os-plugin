// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>

#include <QPointer>

#include "core/RGBActions.h"
#include "core/SyncOption.h"
#include "platform/ColorSchemeSource.h"

class QComboBox;
class QGroupBox;
class QLabel;

/// Loads one profile in dark mode and another one in light mode.
class ColorSchemeSync : public SyncOption
{
    Q_OBJECT

public:
    /// source may be nullptr if the platform is not supported.
    ColorSchemeSync(RGBActions& actions, std::unique_ptr<ColorSchemeSource> source, QObject* parent = nullptr);

    QString         id() const override;
    QString         title() const override;
    nlohmann::json  settings() const override;
    void            setSettings(const nlohmann::json& settings) override;
    void            start() override;
    QWidget*        createWidget() override;
    void            profilesChanged() override;
    void            devicesChanged(bool rescanned) override;

private:
    /// The profile for the current color scheme, empty if there is nothing to load.
    QString         wantedProfile() const;
    void            apply();

    QComboBox*      createProfileBox(QString& setting);
    void            fillProfileBox(QComboBox* box, const QString& selected);
    void            updateStatus();

    RGBActions&                         m_actions;
    std::unique_ptr<ColorSchemeSource>  m_source;

    bool                m_enabled = false;
    QString             m_darkProfile;
    QString             m_lightProfile;

    QPointer<QComboBox> m_darkBox;
    QPointer<QComboBox> m_lightBox;
    QPointer<QLabel>    m_status;
};
