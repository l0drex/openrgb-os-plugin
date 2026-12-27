// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QGroupBox>

class QFormLayout;

/// Frame around the settings of a sync option, with a checkbox to enable the option.
///
/// Unlike with a checkable QGroupBox, the settings can be edited while the option is disabled.
class OptionBox : public QGroupBox
{
    Q_OBJECT

public:
    OptionBox(const QString& title, bool optionEnabled, QWidget* parent = nullptr);

    /// Add the settings here.
    QFormLayout* form() const { return m_form; }

signals:
    /// The user enabled or disabled the option.
    void optionToggled(bool enabled);

private:
    QFormLayout* m_form;
};
