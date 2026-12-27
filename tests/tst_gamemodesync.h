// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>

class GameModeSyncTest : public QObject
{
    Q_OBJECT

private slots:
    void followsGameMode();
    void leavesInactiveToOthers();
    void doesNothingWhenDisabled();
    void toleratesMalformedSettings();
    void savesUserChanges();
    void worksWithoutPlatformSupport();
};
