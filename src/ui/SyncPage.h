// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>
#include <vector>

#include "core/SyncOption.h"

class QWidget;

/// Create the page listing the settings of all options.
QWidget* createSyncPage(const std::vector<std::unique_ptr<SyncOption>>& options);
