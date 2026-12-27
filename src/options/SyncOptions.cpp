// SPDX-License-Identifier: GPL-2.0-or-later

#include "SyncOptions.h"

#include "AccentColorSync.h"
#include "ActivitySync.h"
#include "ColorSchemeSync.h"
#include "GameModeSync.h"
#include "platform/Platform.h"

std::vector<std::unique_ptr<SyncOption>> createSyncOptions(RGBActions& actions)
{
    std::vector<std::unique_ptr<SyncOption>> options;

    options.push_back(std::make_unique<GameModeSync>(actions, Platform::createGameModeSource()));
    options.push_back(std::make_unique<ActivitySync>(actions, Platform::createActivitySource()));
    options.push_back(std::make_unique<ColorSchemeSync>(actions, Platform::createColorSchemeSource()));
    options.push_back(std::make_unique<AccentColorSync>(actions, Platform::createAccentColorSource()));

    return options;
}
