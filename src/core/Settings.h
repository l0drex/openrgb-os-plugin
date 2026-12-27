// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QString>
#include <nlohmann/json.hpp>

/// Read values from settings that may be missing or malformed, e.g. because the user edited them.
namespace Settings
{
    inline bool readBool(const nlohmann::json& settings, const char* key)
    {
        return settings.is_object() && settings.contains(key) && settings[key].is_boolean() && settings[key].get<bool>();
    }

    inline QString readString(const nlohmann::json& settings, const char* key)
    {
        if(settings.is_object() && settings.contains(key) && settings[key].is_string())
        {
            return QString::fromStdString(settings[key].get<std::string>());
        }

        return QString();
    }
}
