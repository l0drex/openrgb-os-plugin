// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>
#include <vector>

#include "core/RGBActions.h"
#include "core/SyncOption.h"

/// Create all available sync options, in the order in which they are displayed.
/// If several options want a profile, the first one wins.
std::vector<std::unique_ptr<SyncOption>> createSyncOptions(RGBActions& actions);
