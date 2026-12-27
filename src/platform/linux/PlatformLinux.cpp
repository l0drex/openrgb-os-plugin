// SPDX-License-Identifier: GPL-2.0-or-later

#include "platform/Platform.h"
#include "PortalColorSchemeSource.h"

std::unique_ptr<ColorSchemeSource> Platform::createColorSchemeSource()
{
    return std::make_unique<PortalColorSchemeSource>();
}
