// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>

#include "AccentColorSource.h"
#include "ActivitySource.h"
#include "ColorSchemeSource.h"
#include "GameModeSource.h"

/// Factories for everything that depends on the operating system.
/// Exactly one implementation is compiled in, see src.pri.
/// A factory returns nullptr if the platform does not support the feature.
namespace Platform
{
    std::unique_ptr<ColorSchemeSource> createColorSchemeSource();
    std::unique_ptr<AccentColorSource> createAccentColorSource();
    std::unique_ptr<GameModeSource> createGameModeSource();
    std::unique_ptr<ActivitySource> createActivitySource();
}
