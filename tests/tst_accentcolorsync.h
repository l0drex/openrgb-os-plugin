// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>

class AccentColorSyncTest : public QObject
{
    Q_OBJECT

private slots:
    void followsAccentColor();
    void doesNothingWhenDisabled();
    void reappliesWhenReplaced();
    void savesAndAppliesUserChanges();
    void worksWithoutPlatformSupport();
    void skipsDeselectedDevices();
    void selectsDevices();
};
