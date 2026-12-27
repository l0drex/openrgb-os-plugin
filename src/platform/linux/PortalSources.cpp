// SPDX-License-Identifier: GPL-2.0-or-later

#include "PortalSources.h"

PortalColorSchemeSource::PortalColorSchemeSource(QObject* parent)
    : ColorSchemeSource(parent)
    , m_setting(QStringLiteral("color-scheme"))
{
    connect(&m_setting, &PortalSetting::received, this, &PortalColorSchemeSource::update);
}

void PortalColorSchemeSource::start()
{
    m_setting.start();
}

void PortalColorSchemeSource::update(const QVariant& value)
{
    // The specification says to treat unknown values as "no preference"
    switch(value.toUInt())
    {
        case 1:     setCurrent(ColorScheme::Dark);          break;
        case 2:     setCurrent(ColorScheme::Light);         break;
        default:    setCurrent(ColorScheme::NoPreference);  break;
    }
}
