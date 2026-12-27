// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QComboBox>

#include "core/RGBActions.h"

/// Lets the user select one of the OpenRGB profiles, or none.
class ProfileBox : public QComboBox
{
    Q_OBJECT

public:
    ProfileBox(const RGBActions& actions, const QString& selected, QWidget* parent = nullptr);

    /// Update the list of profiles, keeping the selection.
    void refresh();

signals:
    /// The user selected a profile. The name is empty for none.
    void profileSelected(const QString& name);

private:
    void fill(const QString& selected);

    const RGBActions& m_actions;
};
