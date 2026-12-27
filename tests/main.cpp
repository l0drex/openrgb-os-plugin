// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QTest>

#include "tst_accentcolorsync.h"
#include "tst_activitysync.h"
#include "tst_colorschemesync.h"
#include "tst_gamemodesync.h"
#include "tst_profilechooser.h"
#ifdef Q_OS_LINUX
#include "tst_kdeactivities.h"
#include "tst_portal.h"
#endif

int main(int argc, char** argv)
{
    QApplication        app(argc, argv);
    int                 failures = 0;

    AccentColorSyncTest accentColorSync;
    failures += QTest::qExec(&accentColorSync, argc, argv);

    ActivitySyncTest    activitySync;
    failures += QTest::qExec(&activitySync, argc, argv);

    ColorSchemeSyncTest colorSchemeSync;
    failures += QTest::qExec(&colorSchemeSync, argc, argv);

    GameModeSyncTest    gameModeSync;
    failures += QTest::qExec(&gameModeSync, argc, argv);

    ProfileChooserTest  profileChooser;
    failures += QTest::qExec(&profileChooser, argc, argv);

#ifdef Q_OS_LINUX
    KdeActivitiesTest   kdeActivities;
    failures += QTest::qExec(&kdeActivities, argc, argv);

    PortalTest          portal;
    failures += QTest::qExec(&portal, argc, argv);
#endif

    return failures;
}
