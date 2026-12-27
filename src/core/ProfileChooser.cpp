// SPDX-License-Identifier: GPL-2.0-or-later

#include "ProfileChooser.h"

#include "SyncOption.h"

ProfileChooser::ProfileChooser(RGBActions& actions, QObject* parent)
    : QObject(parent)
    , m_actions(actions)
{
}

void ProfileChooser::add(SyncOption* option)
{
    m_options.push_back(option);
    connect(option, &SyncOption::wantedProfileChanged, this, &ProfileChooser::update);
    connect(option, &SyncOption::devicesReleased, this, &ProfileChooser::reload);
}

void ProfileChooser::reload()
{
    if(!m_current.isEmpty())
    {
        m_actions.loadProfile(m_current);
    }
}

void ProfileChooser::update()
{
    QString wanted;

    for(const SyncOption* option : m_options)
    {
        wanted = option->wantedProfile();

        if(!wanted.isEmpty())
        {
            break;
        }
    }

    if(wanted != m_current)
    {
        m_current = wanted;
        reload();
    }
}
