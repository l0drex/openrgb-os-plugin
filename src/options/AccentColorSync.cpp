// SPDX-License-Identifier: GPL-2.0-or-later

#include "AccentColorSync.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "core/Settings.h"
#include "ui/OptionBox.h"

namespace
{
    const char* const KEY_ENABLED   = "enabled";
    const char* const KEY_EXCLUDED  = "excluded_devices";
}

AccentColorSync::AccentColorSync(RGBActions& actions, std::unique_ptr<AccentColorSource> source, QObject* parent)
    : SyncOption(parent)
    , m_actions(actions)
    , m_source(std::move(source))
{
    if(m_source)
    {
        connect(m_source.get(), &AccentColorSource::changed, this, [this]()
        {
            updateStatus();
            apply();
        });
    }
}

QString AccentColorSync::id() const
{
    return QStringLiteral("accent_color");
}

QString AccentColorSync::title() const
{
    return tr("Accent color");
}

nlohmann::json AccentColorSync::settings() const
{
    nlohmann::json excluded = nlohmann::json::array();

    for(const QString& device : m_excluded)
    {
        excluded.push_back(device.toStdString());
    }

    return
    {
        { KEY_ENABLED,  m_enabled   },
        { KEY_EXCLUDED, excluded    },
    };
}

void AccentColorSync::setSettings(const nlohmann::json& settings)
{
    m_enabled = Settings::readBool(settings, KEY_ENABLED);
    m_excluded.clear();

    if(settings.is_object() && settings.contains(KEY_EXCLUDED) && settings[KEY_EXCLUDED].is_array())
    {
        for(const nlohmann::json& device : settings[KEY_EXCLUDED])
        {
            if(device.is_string())
            {
                m_excluded.insert(QString::fromStdString(device.get<std::string>()));
            }
        }
    }
}

void AccentColorSync::start()
{
    if(m_source)
    {
        m_source->start();
    }
}

void AccentColorSync::apply()
{
    if(!m_enabled || !m_source || !m_source->current().isValid())
    {
        return;
    }

    QStringList selected;

    for(const Device& device : m_actions.devices())
    {
        if(m_excluded.count(device.id) == 0)
        {
            selected << device.id;
        }
    }

    if(!selected.isEmpty())
    {
        m_actions.setColor(m_source->current(), selected);
    }
}

void AccentColorSync::profileLoaded()
{
    apply();
}

void AccentColorSync::devicesChanged()
{
    updateDevices();
    apply();
}

QWidget* AccentColorSync::createWidget()
{
    OptionBox*      group   = new OptionBox(title(), m_enabled);
    QFormLayout*    form    = group->form();
    QLabel*         hint    = new QLabel(tr("Replaces the colors of the profile on the selected devices."));

    group->setEnabled(m_source != nullptr);
    hint->setWordWrap(true);

    QWidget* devices = new QWidget();
    m_deviceList = new QVBoxLayout(devices);
    m_deviceList->setContentsMargins(0, 0, 0, 0);
    m_devices.clear();

    m_status = new QLabel();
    form->addRow(hint);
    form->addRow(tr("Current system setting:"), m_status);
    form->addRow(tr("Devices:"), devices);

    updateStatus();
    updateDevices();

    connect(group, &OptionBox::optionToggled, this, [this](bool checked)
    {
        m_enabled = checked;
        emit settingsChanged();

        if(checked)
        {
            apply();
        }
        else
        {
            emit devicesReleased();
        }
    });

    return group;
}

void AccentColorSync::updateDevices()
{
    if(!m_deviceList)
    {
        return;
    }

    const std::vector<Device> devices = m_actions.devices();

    if(devices == m_devices && m_deviceList->count() > 0)
    {
        return;
    }

    m_devices = devices;

    while(QLayoutItem* item = m_deviceList->takeAt(0))
    {
        delete item->widget();
        delete item;
    }

    if(m_devices.empty())
    {
        m_deviceList->addWidget(new QLabel(tr("No devices found")));
    }

    for(const Device& device : m_devices)
    {
        // A single & would underline the next character
        QCheckBox* checkBox = new QCheckBox(QString(device.name).replace(QLatin1Char('&'), QLatin1String("&&")));
        checkBox->setChecked(m_excluded.count(device.id) == 0);
        m_deviceList->addWidget(checkBox);

        connect(checkBox, &QCheckBox::toggled, this, [this, id = device.id](bool checked)
        {
            if(checked)
            {
                m_excluded.erase(id);
                emit settingsChanged();
                apply();
            }
            else
            {
                m_excluded.insert(id);
                emit settingsChanged();

                if(m_enabled)
                {
                    emit devicesReleased();
                }
            }
        });
    }
}

void AccentColorSync::updateStatus()
{
    if(!m_status)
    {
        return;
    }

    if(!m_source)
    {
        m_status->setText(tr("Not supported on this platform"));
    }
    else if(!m_source->current().isValid())
    {
        m_status->setText(tr("No accent color"));
    }
    else
    {
        const QString name = m_source->current().name();
        m_status->setText(QStringLiteral("<span style=\"color:%1\">\u25A0</span> %1").arg(name));
    }
}
