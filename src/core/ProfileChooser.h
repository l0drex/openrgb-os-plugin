// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <vector>

#include <QObject>
#include <QString>

#include "RGBActions.h"

class SyncOption;

/// Decides which profile to load if several options want one.
class ProfileChooser : public QObject
{
    Q_OBJECT

public:
    explicit ProfileChooser(RGBActions& actions, QObject* parent = nullptr);

    /// Options that were added earlier take precedence. They must outlive the chooser.
    void add(SyncOption* option);

    /// Load the chosen profile again, after something else has replaced it.
    void reload();

private:
    void update();

    RGBActions&                 m_actions;
    std::vector<SyncOption*>    m_options;
    /// Empty if no option wants a profile.
    QString                     m_current;
};
