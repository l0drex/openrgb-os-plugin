// SPDX-License-Identifier: GPL-2.0-or-later

#include "ProfileBox.h"

#include <QSignalBlocker>

ProfileBox::ProfileBox(const RGBActions& actions, const QString& selected, QWidget* parent)
    : QComboBox(parent)
    , m_actions(actions)
{
    fill(selected);

    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]()
    {
        emit profileSelected(currentData().toString());
    });
}

void ProfileBox::refresh()
{
    fill(currentData().toString());
}

void ProfileBox::fill(const QString& selected)
{
    const QSignalBlocker blocker(this);

    clear();
    addItem(tr("Do nothing"), QString());

    for(const QString& profile : m_actions.profiles())
    {
        addItem(profile, profile);
    }

    // Keep a deleted profile selected, instead of silently changing the setting
    if(findData(selected) < 0)
    {
        addItem(tr("%1 (missing)").arg(selected), selected);
    }

    setCurrentIndex(findData(selected));
}
