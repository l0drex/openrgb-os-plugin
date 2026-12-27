// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QString>
#include <QStringList>

/// What a sync option may do to OpenRGB. Keeps the options independent of the plugin API.
class RGBActions
{
public:
    virtual ~RGBActions() = default;

    virtual QStringList profiles() const                    = 0;
    virtual bool        loadProfile(const QString& name)    = 0;
};
