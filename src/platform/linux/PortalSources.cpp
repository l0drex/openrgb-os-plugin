// SPDX-License-Identifier: GPL-2.0-or-later

#include "PortalSources.h"

#include <QDBusArgument>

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

PortalAccentColorSource::PortalAccentColorSource(QObject* parent)
    : AccentColorSource(parent)
    , m_setting(QStringLiteral("accent-color"))
{
    connect(&m_setting, &PortalSetting::received, this, &PortalAccentColorSource::update);
}

void PortalAccentColorSource::start()
{
    m_setting.start();
}

void PortalAccentColorSource::update(const QVariant& value)
{
    const QDBusArgument argument = value.value<QDBusArgument>();

    if(argument.currentSignature() != QLatin1String("(ddd)"))
    {
        setCurrent(QColor());
        return;
    }

    double red, green, blue;
    argument.beginStructure();
    argument >> red >> green >> blue;
    argument.endStructure();

    // The specification says to treat values out of range as "no accent color"
    const auto valid = [](double component) { return component >= 0.0 && component <= 1.0; };

    if(valid(red) && valid(green) && valid(blue))
    {
        setCurrent(QColor(qRound(red * 255), qRound(green * 255), qRound(blue * 255)));
    }
    else
    {
        setCurrent(QColor());
    }
}
