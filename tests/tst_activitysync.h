// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>

class ActivitySyncTest : public QObject
{
    Q_OBJECT

private slots:
    void followsActivity();
    void toleratesMalformedSettings();
    void savesUserChanges();
    void updatesRows();
    void worksWithoutPlatformSupport();
};
