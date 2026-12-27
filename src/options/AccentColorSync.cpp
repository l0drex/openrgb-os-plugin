// SPDX-License-Identifier: GPL-2.0-or-later

#include "AccentColorSync.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>

namespace
{
    const char* const KEY_ENABLED = "enabled";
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
    return {{ KEY_ENABLED, m_enabled }};
}

void AccentColorSync::setSettings(const nlohmann::json& settings)
{
    if(settings.is_object())
    {
        const auto enabled  = settings.find(KEY_ENABLED);
        m_enabled           = enabled != settings.end() && enabled->is_boolean() && enabled->get<bool>();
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
    if(m_enabled && m_source && m_source->current().isValid())
    {
        m_actions.setColor(m_source->current());
    }
}

void AccentColorSync::profileLoaded()
{
    apply();
}

void AccentColorSync::devicesChanged(bool)
{
    apply();
}

QWidget* AccentColorSync::createWidget()
{
    QGroupBox*      group   = new QGroupBox(title());
    QFormLayout*    form    = new QFormLayout(group);
    QLabel*         hint    = new QLabel(tr("Shows the accent color on all devices, replacing the colors of the profile."));

    group->setCheckable(true);
    group->setChecked(m_enabled);
    group->setEnabled(m_source != nullptr);
    hint->setWordWrap(true);

    m_status = new QLabel();
    form->addRow(hint);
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
