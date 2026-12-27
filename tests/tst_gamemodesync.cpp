// SPDX-License-Identifier: GPL-2.0-or-later

#include "tst_gamemodesync.h"

#include <QFloat16> // Qt 5 test headers need the complete type with recent compilers
#include <QCheckBox>
#include <QSignalSpy>
#include <QTest>

#include "options/GameModeSync.h"
#include "ui/ProfileBox.h"

using nlohmann::json;

namespace
{
    struct FakeActions : RGBActions
    {
        QStringList profiles() const override           { return {"Desk", "Game"}; }
        bool        loadProfile(const QString&) override { return true; }
        std::vector<Device> devices() const override { return {}; }
        void        setColor(const QColor&, const QStringList&) override {}
    };

    struct FakeSource : GameModeSource
    {
        void start() override       {}
        void set(bool active)       { setActive(active); }
    };

    const json SETTINGS = {{"enabled", true}, {"active_profile", "Game"}, {"inactive_profile", "Desk"}};

    struct Fixture
    {
        FakeActions     actions;
        FakeSource*     source = new FakeSource();
        GameModeSync    sync { actions, std::unique_ptr<GameModeSource>(source) };
    };
}

void GameModeSyncTest::followsGameMode()
{
    Fixture     f;
    QSignalSpy  changed(&f.sync, &SyncOption::wantedProfileChanged);
    f.sync.setSettings(SETTINGS);
    QCOMPARE(f.sync.settings(), SETTINGS);
    QCOMPARE(f.sync.wantedProfile(), QString());

    f.source->set(false);
    QCOMPARE(f.sync.wantedProfile(), QString("Desk"));
    f.source->set(true);
    f.source->set(true);
    QCOMPARE(f.sync.wantedProfile(), QString("Game"));
    QCOMPARE(int(changed.count()), 2);
}

void GameModeSyncTest::leavesInactiveToOthers()
{
    Fixture f;
    f.sync.setSettings({{"enabled", true}, {"active_profile", "Game"}});
    f.source->set(true);
    QCOMPARE(f.sync.wantedProfile(), QString("Game"));
    f.source->set(false);
    QCOMPARE(f.sync.wantedProfile(), QString());
}

void GameModeSyncTest::doesNothingWhenDisabled()
{
    Fixture f;
    json settings = SETTINGS;
    settings["enabled"] = false;
    f.sync.setSettings(settings);
    f.source->set(true);
    QCOMPARE(f.sync.wantedProfile(), QString());
}

void GameModeSyncTest::toleratesMalformedSettings()
{
    Fixture f;
    f.source->set(true);
    f.sync.setSettings(nullptr);
    f.sync.setSettings(json::array({1}));
    f.sync.setSettings({{"enabled", true}, {"active_profile", 5}});
    QCOMPARE(f.sync.wantedProfile(), QString());
}

void GameModeSyncTest::savesUserChanges()
{
    Fixture f;
    f.source->set(true);

    QSignalSpy                  saved(&f.sync, &SyncOption::settingsChanged);
    std::unique_ptr<QWidget>    widget(f.sync.createWidget());
    const QList<ProfileBox*>    boxes = widget->findChildren<ProfileBox*>();
    QCOMPARE(int(boxes.size()), 2);

    widget->findChild<QCheckBox*>()->setChecked(true);
    boxes[0]->setCurrentIndex(boxes[0]->findData("Game"));
    boxes[1]->setCurrentIndex(boxes[1]->findData("Desk"));

    QCOMPARE(int(saved.count()), 3);
    QCOMPARE(f.sync.settings(), SETTINGS);
    QCOMPARE(f.sync.wantedProfile(), QString("Game"));
}

void GameModeSyncTest::worksWithoutPlatformSupport()
{
    FakeActions     actions;
    GameModeSync    sync(actions, nullptr);
    sync.setSettings(SETTINGS);
    sync.start();
    std::unique_ptr<QWidget> widget(sync.createWidget());
    QVERIFY(!widget->isEnabled());
    QCOMPARE(sync.wantedProfile(), QString());
}
