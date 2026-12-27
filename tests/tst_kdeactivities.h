// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>

/// Tests against a fake activity manager. Needs a private session bus, see tests.pro.
class KdeActivitiesTest : public QObject
{
    Q_OBJECT

private slots:
    void readsAndFollows();
    void staysEmptyOnOtherDesktops();
};
