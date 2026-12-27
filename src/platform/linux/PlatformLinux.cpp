// SPDX-License-Identifier: GPL-2.0-or-later

#include "platform/Platform.h"
#include "PortalSources.h"

std::unique_ptr<ColorSchemeSource> Platform::createColorSchemeSource()
{
    return std::make_unique<PortalColorSchemeSource>();
}

std::unique_ptr<AccentColorSource> Platform::createAccentColorSource()
{
    return std::make_unique<PortalAccentColorSource>();
}
