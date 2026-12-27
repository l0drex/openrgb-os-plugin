// SPDX-License-Identifier: GPL-2.0-or-later

#include "platform/Platform.h"
#include "KdeActivitySource.h"
#include "PortalGameModeSource.h"
#include "PortalSources.h"

std::unique_ptr<ColorSchemeSource> Platform::createColorSchemeSource()
{
    return std::make_unique<PortalColorSchemeSource>();
}

std::unique_ptr<AccentColorSource> Platform::createAccentColorSource()
{
    return std::make_unique<PortalAccentColorSource>();
}

std::unique_ptr<GameModeSource> Platform::createGameModeSource()
{
    return std::make_unique<PortalGameModeSource>();
}

std::unique_ptr<ActivitySource> Platform::createActivitySource()
{
    return std::make_unique<KdeActivitySource>();
}
