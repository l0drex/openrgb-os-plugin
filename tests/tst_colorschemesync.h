// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>

class ColorSchemeSyncTest : public QObject
{
    Q_OBJECT

private slots:
    void switchesProfiles();
    void doesNothingWhenDisabled();
    void doesNothingWithoutProfile();
    void toleratesMalformedSettings();
    void savesAndAppliesUserChanges();
    void keepsMissingProfile();
    void worksWithoutPlatformSupport();
    void reappliesAfterRescan();
};
