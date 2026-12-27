// SPDX-License-Identifier: GPL-2.0-or-later

#include "OptionBox.h"

#include <QCheckBox>
#include <QFormLayout>

OptionBox::OptionBox(const QString& title, bool optionEnabled, QWidget* parent)
    : QGroupBox(title, parent)
    , m_form(new QFormLayout(this))
{
    // Next to the fields, however long the other labels are
    m_form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    QCheckBox* checkBox = new QCheckBox(tr("Enable"));
    checkBox->setChecked(optionEnabled);
    m_form->addRow(checkBox);

    connect(checkBox, &QCheckBox::toggled, this, &OptionBox::optionToggled);
}
