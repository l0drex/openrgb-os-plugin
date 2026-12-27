// SPDX-License-Identifier: GPL-2.0-or-later

#include "SyncOptions.h"

#include "ColorSchemeSync.h"
#include "platform/Platform.h"

std::vector<std::unique_ptr<SyncOption>> createSyncOptions(RGBActions& actions)
{
    std::vector<std::unique_ptr<SyncOption>> options;

    options.push_back(std::make_unique<ColorSchemeSync>(actions, Platform::createColorSchemeSource()));

    return options;
}
