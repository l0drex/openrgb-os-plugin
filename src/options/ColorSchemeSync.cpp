// SPDX-License-Identifier: GPL-2.0-or-later

#include "ColorSchemeSync.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QSignalBlocker>

namespace
{
    const char* const KEY_ENABLED       = "enabled";
    const char* const KEY_DARK_PROFILE  = "dark_profile";
    const char* const KEY_LIGHT_PROFILE = "light_profile";

    QString readString(const nlohmann::json& settings, const char* key)
    {
        const auto it = settings.find(key);
        return (it != settings.end() && it->is_string()) ? QString::fromStdString(it->get<std::string>()) : QString();
    }
}

ColorSchemeSync::ColorSchemeSync(RGBActions& actions, std::unique_ptr<ColorSchemeSource> source, QObject* parent)
    : SyncOption(parent)
    , m_actions(actions)
    , m_source(std::move(source))
{
    if(m_source)
    {
        connect(m_source.get(), &ColorSchemeSource::changed, this, [this]()
        {
            updateStatus();
            apply();
        });
    }
}

QString ColorSchemeSync::id() const
{
    return QStringLiteral("color_scheme");
}

QString ColorSchemeSync::title() const
{
    return tr("Dark and light mode");
}

nlohmann::json ColorSchemeSync::settings() const
{
    return
    {
        { KEY_ENABLED,          m_enabled                       },
        { KEY_DARK_PROFILE,     m_darkProfile.toStdString()     },
        { KEY_LIGHT_PROFILE,    m_lightProfile.toStdString()    },
    };
}

void ColorSchemeSync::setSettings(const nlohmann::json& settings)
{
    if(!settings.is_object())
    {
        return;
    }

    const auto enabled  = settings.find(KEY_ENABLED);
    m_enabled           = enabled != settings.end() && enabled->is_boolean() && enabled->get<bool>();
    m_darkProfile       = readString(settings, KEY_DARK_PROFILE);
    m_lightProfile      = readString(settings, KEY_LIGHT_PROFILE);
}

void ColorSchemeSync::start()
{
    if(m_source)
    {
        m_source->start();
    }
}

QString ColorSchemeSync::wantedProfile() const
{
    switch(m_source ? m_source->current() : ColorScheme::Unknown)
    {
        case ColorScheme::Dark:
            return m_darkProfile;

        // Desktops such as GNOME report "no preference" instead of "light"
        case ColorScheme::NoPreference:
        case ColorScheme::Light:
            return m_lightProfile;

        case ColorScheme::Unknown:
            break;
    }

    return QString();
}

void ColorSchemeSync::apply()
{
    const QString profile = wantedProfile();

    if(m_enabled && !profile.isEmpty())
    {
        m_actions.loadProfile(profile);
    }
}

QWidget* ColorSchemeSync::createWidget()
{
    QGroupBox*      group   = new QGroupBox(title());
    QFormLayout*    form    = new QFormLayout(group);

    group->setCheckable(true);
    group->setChecked(m_enabled);
    group->setEnabled(m_source != nullptr);

    m_darkBox   = createProfileBox(m_darkProfile);
    m_lightBox  = createProfileBox(m_lightProfile);
    m_status    = new QLabel();

    form->addRow(tr("Profile in dark mode:"), m_darkBox);
    form->addRow(tr("Profile in light mode:"), m_lightBox);
    form->addRow(tr("Current system setting:"), m_status);

    updateStatus();

    connect(group, &QGroupBox::toggled, this, [this](bool checked)
    {
        m_enabled = checked;
        emit settingsChanged();
        apply();
    });

    return group;
}

QComboBox* ColorSchemeSync::createProfileBox(QString& setting)
{
    QComboBox* box = new QComboBox();
    fillProfileBox(box, setting);

    connect(box, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, box, &setting]()
    {
        const QString before = wantedProfile();

        setting = box->currentData().toString();
        emit settingsChanged();

        // Do not reload when editing the profile of the inactive mode
        if(wantedProfile() != before)
        {
            apply();
        }
    });

    return box;
}

void ColorSchemeSync::fillProfileBox(QComboBox* box, const QString& selected)
{
    const QSignalBlocker blocker(box);

    box->clear();
    box->addItem(tr("Do nothing"), QString());

    for(const QString& profile : m_actions.profiles())
    {
        box->addItem(profile, profile);
    }

    // Keep a deleted profile selected, instead of silently changing the setting
    if(box->findData(selected) < 0)
    {
        box->addItem(tr("%1 (missing)").arg(selected), selected);
    }

    box->setCurrentIndex(box->findData(selected));
}

void ColorSchemeSync::profilesChanged()
{
    if(m_darkBox && m_lightBox)
    {
        fillProfileBox(m_darkBox, m_darkProfile);
        fillProfileBox(m_lightBox, m_lightProfile);
    }
}

void ColorSchemeSync::devicesChanged(bool rescanned)
{
    // OpenRGB itself applies the active profile to hotplugged devices
    if(rescanned)
    {
        apply();
    }
}

void ColorSchemeSync::updateStatus()
{
    if(!m_status)
    {
        return;
    }

    if(!m_source)
    {
        m_status->setText(tr("Not supported on this platform"));
        return;
    }

    switch(m_source->current())
    {
        case ColorScheme::Dark:         m_status->setText(tr("Dark"));                              break;
        case ColorScheme::Light:        m_status->setText(tr("Light"));                             break;
        case ColorScheme::NoPreference: m_status->setText(tr("No preference (treated as light)"));  break;
        case ColorScheme::Unknown:      m_status->setText(tr("Unknown"));                           break;
    }
}
