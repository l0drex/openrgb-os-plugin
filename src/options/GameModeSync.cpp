// SPDX-License-Identifier: GPL-2.0-or-later

#include "GameModeSync.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>

#include "core/Settings.h"
#include "ui/ProfileBox.h"

namespace
{
    const char* const KEY_ENABLED           = "enabled";
    const char* const KEY_ACTIVE_PROFILE    = "active_profile";
    const char* const KEY_INACTIVE_PROFILE  = "inactive_profile";
}

GameModeSync::GameModeSync(RGBActions& actions, std::unique_ptr<GameModeSource> source, QObject* parent)
    : SyncOption(parent)
    , m_actions(actions)
    , m_source(std::move(source))
{
    if(m_source)
    {
        connect(m_source.get(), &GameModeSource::changed, this, [this]()
        {
            updateStatus();
            emit wantedProfileChanged();
        });
    }
}

QString GameModeSync::id() const
{
    return QStringLiteral("game_mode");
}

QString GameModeSync::title() const
{
    return tr("Game mode");
}

nlohmann::json GameModeSync::settings() const
{
    return
    {
        { KEY_ENABLED,          m_enabled                       },
        { KEY_ACTIVE_PROFILE,   m_activeProfile.toStdString()   },
        { KEY_INACTIVE_PROFILE, m_inactiveProfile.toStdString() },
    };
}

void GameModeSync::setSettings(const nlohmann::json& settings)
{
    m_enabled           = Settings::readBool(settings, KEY_ENABLED);
    m_activeProfile     = Settings::readString(settings, KEY_ACTIVE_PROFILE);
    m_inactiveProfile   = Settings::readString(settings, KEY_INACTIVE_PROFILE);
}

void GameModeSync::start()
{
    if(m_source)
    {
        m_source->start();
    }
}

QString GameModeSync::wantedProfile() const
{
    if(!m_enabled || !m_source || !m_source->active().has_value())
    {
        return QString();
    }

    return *m_source->active() ? m_activeProfile : m_inactiveProfile;
}

QWidget* GameModeSync::createWidget()
{
    QGroupBox*      group   = new QGroupBox(title());
    QFormLayout*    form    = new QFormLayout(group);

    group->setCheckable(true);
    group->setChecked(m_enabled);
    group->setEnabled(m_source != nullptr);

    m_activeBox     = createProfileBox(m_activeProfile);
    m_inactiveBox   = createProfileBox(m_inactiveProfile);
    m_status        = new QLabel();

    m_inactiveBox->setToolTip(tr("Select \"Do nothing\" to leave this to the options below."));

    form->addRow(tr("Profile while a game is running:"), m_activeBox);
    form->addRow(tr("Profile otherwise:"), m_inactiveBox);
    form->addRow(tr("Current state:"), m_status);

    updateStatus();

    connect(group, &QGroupBox::toggled, this, [this](bool checked)
    {
        m_enabled = checked;
        emit settingsChanged();
        emit wantedProfileChanged();
    });

    return group;
}

ProfileBox* GameModeSync::createProfileBox(QString& setting)
{
    ProfileBox* box = new ProfileBox(m_actions, setting);

    connect(box, &ProfileBox::profileSelected, this, [this, &setting](const QString& name)
    {
        setting = name;
        emit settingsChanged();
        emit wantedProfileChanged();
    });

    return box;
}

void GameModeSync::profilesChanged()
{
    if(m_activeBox && m_inactiveBox)
    {
        m_activeBox->refresh();
        m_inactiveBox->refresh();
    }
}

void GameModeSync::updateStatus()
{
    if(!m_status)
    {
        return;
    }

    if(!m_source)
    {
        m_status->setText(tr("Not supported on this platform"));
    }
    else if(!m_source->active().has_value())
    {
        m_status->setText(tr("Unknown"));
    }
    else
    {
        m_status->setText(*m_source->active() ? tr("Active") : tr("Not active"));
    }
}
