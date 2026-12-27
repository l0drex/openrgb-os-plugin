// SPDX-License-Identifier: GPL-2.0-or-later

#include "ActivitySync.h"

#include <QFormLayout>
#include <QLabel>

#include "core/Settings.h"
#include "ui/OptionBox.h"
#include "ui/ProfileBox.h"

namespace
{
    const char* const KEY_ENABLED   = "enabled";
    const char* const KEY_PROFILES  = "profiles";
}

ActivitySync::ActivitySync(RGBActions& actions, std::unique_ptr<ActivitySource> source, QObject* parent)
    : SyncOption(parent)
    , m_actions(actions)
    , m_source(std::move(source))
{
    if(m_source)
    {
        connect(m_source.get(), &ActivitySource::activitiesChanged, this, &ActivitySync::updateWidget);
        connect(m_source.get(), &ActivitySource::currentChanged, this, [this]()
        {
            updateStatus();
            emit wantedProfileChanged();
        });
    }
}

QString ActivitySync::id() const
{
    return QStringLiteral("activity");
}

QString ActivitySync::title() const
{
    return tr("Activity");
}

nlohmann::json ActivitySync::settings() const
{
    nlohmann::json profiles = nlohmann::json::object();

    for(const auto& [activity, profile] : m_profiles)
    {
        profiles[activity.toStdString()] = profile.toStdString();
    }

    return
    {
        { KEY_ENABLED,  m_enabled   },
        { KEY_PROFILES, profiles    },
    };
}

void ActivitySync::setSettings(const nlohmann::json& settings)
{
    m_enabled = Settings::readBool(settings, KEY_ENABLED);
    m_profiles.clear();

    if(settings.is_object() && settings.contains(KEY_PROFILES) && settings[KEY_PROFILES].is_object())
    {
        for(const auto& entry : settings[KEY_PROFILES].items())
        {
            if(entry.value().is_string())
            {
                m_profiles[QString::fromStdString(entry.key())] = QString::fromStdString(entry.value().get<std::string>());
            }
        }
    }
}

void ActivitySync::start()
{
    if(m_source)
    {
        m_source->start();
    }
}

QString ActivitySync::profileOf(const QString& activity) const
{
    const auto profile = m_profiles.find(activity);
    return profile != m_profiles.end() ? profile->second : QString();
}

QString ActivitySync::wantedProfile() const
{
    return m_enabled && m_source ? profileOf(m_source->current()) : QString();
}

QWidget* ActivitySync::createWidget()
{
    m_group     = new OptionBox(title(), m_enabled);
    m_status    = new QLabel();
    m_group->form()->addRow(m_status);

    updateWidget();

    connect(m_group, &OptionBox::optionToggled, this, [this](bool checked)
    {
        m_enabled = checked;
        emit settingsChanged();
        emit wantedProfileChanged();
    });

    return m_group;
}

void ActivitySync::updateWidget()
{
    if(!m_group)
    {
        return;
    }

    delete m_rows;
    m_rows = new QWidget();

    QFormLayout* form = new QFormLayout(m_rows);
    form->setContentsMargins(0, 0, 0, 0);
    form->setLabelAlignment(m_group->form()->labelAlignment());

    if(m_source)
    {
        for(const Activity& activity : m_source->activities())
        {
            ProfileBox* box = new ProfileBox(m_actions, profileOf(activity.id));
            QLabel*     label = new QLabel(tr("Profile in %1:").arg(activity.name));

            label->setTextFormat(Qt::PlainText);
            form->addRow(label, box);

            connect(box, &ProfileBox::profileSelected, this, [this, id = activity.id](const QString& name)
            {
                if(name.isEmpty())
                {
                    m_profiles.erase(id);
                }
                else
                {
                    m_profiles[id] = name;
                }

                emit settingsChanged();
                emit wantedProfileChanged();
            });
        }
    }

    // Below the checkbox
    m_group->form()->insertRow(1, m_rows);
    m_group->setEnabled(m_source && !m_source->activities().empty());

    updateStatus();
}

void ActivitySync::profilesChanged()
{
    if(m_rows)
    {
        for(ProfileBox* box : m_rows->findChildren<ProfileBox*>())
        {
            box->refresh();
        }
    }
}

void ActivitySync::updateStatus()
{
    if(!m_status)
    {
        return;
    }

    m_status->setTextFormat(Qt::PlainText);

    if(!m_source)
    {
        m_status->setText(tr("Not supported on this platform"));
        return;
    }

    if(m_source->activities().empty())
    {
        m_status->setText(tr("No activities found. They are a feature of KDE Plasma."));
        return;
    }

    QString name = tr("Unknown");

    for(const Activity& activity : m_source->activities())
    {
        if(activity.id == m_source->current())
        {
            name = activity.name;
        }
    }

    m_status->setText(tr("Current activity: %1").arg(name));
}
