// SPDX-License-Identifier: GPL-2.0-or-later

#include "platform/Platform.h"

std::unique_ptr<ColorSchemeSource> Platform::createColorSchemeSource()
{
    return nullptr;
}

std::unique_ptr<AccentColorSource> Platform::createAccentColorSource()
{
    return nullptr;
}

std::unique_ptr<GameModeSource> Platform::createGameModeSource()
{
    return nullptr;
}

std::unique_ptr<ActivitySource> Platform::createActivitySource()
{
    return nullptr;
}
