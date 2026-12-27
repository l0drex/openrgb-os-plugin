// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>

class ProfileChooserTest : public QObject
{
    Q_OBJECT

private slots:
    void prefersEarlierOptions();
    void loadsOnlyChanges();
    void reloads();
};
