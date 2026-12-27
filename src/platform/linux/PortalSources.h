// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "PortalSetting.h"
#include "platform/AccentColorSource.h"
#include "platform/ColorSchemeSource.h"

class PortalColorSchemeSource : public ColorSchemeSource
{
    Q_OBJECT

public:
    explicit PortalColorSchemeSource(QObject* parent = nullptr);
    void start() override;

private:
    void update(const QVariant& value);

    PortalSetting m_setting;
};

class PortalAccentColorSource : public AccentColorSource
{
    Q_OBJECT

public:
    explicit PortalAccentColorSource(QObject* parent = nullptr);
    void start() override;

private:
    void update(const QVariant& value);

    PortalSetting m_setting;
};
