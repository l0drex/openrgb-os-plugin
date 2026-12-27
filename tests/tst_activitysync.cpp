// SPDX-License-Identifier: GPL-2.0-or-later

#include "tst_activitysync.h"

#include <QFloat16> // Qt 5 test headers need the complete type with recent compilers
#include <QCheckBox>
#include <QSignalSpy>
#include <QTest>

#include "options/ActivitySync.h"
#include "ui/ProfileBox.h"

using nlohmann::json;

namespace
{
    struct FakeActions : RGBActions
    {
        QStringList available { "Day", "Night" };

        QStringList profiles() const override           { return available; }
        bool        loadProfile(const QString&) override { return true; }
        std::vector<Device> devices() const override { return {}; }
        void        setColor(const QColor&, const QStringList&) override {}
    };

    struct FakeSource : ActivitySource
    {
        void start() override                               {}
        void set(const QString& id)                         { setCurrent(id); }
        void setAll(const std::vector<Activity>& activities) { setActivities(activities); }
    };

    const json SETTINGS = {{"enabled", true}, {"profiles", {{"a", "Day"}, {"b", "Night"}}}};

    struct Fixture
    {
        FakeActions     actions;
        FakeSource*     source = new FakeSource();
        ActivitySync    sync { actions, std::unique_ptr<ActivitySource>(source) };
    };
}

void ActivitySyncTest::followsActivity()
{
    Fixture     f;
    QSignalSpy  changed(&f.sync, &SyncOption::wantedProfileChanged);
    f.sync.setSettings(SETTINGS);
    QCOMPARE(f.sync.settings(), SETTINGS);
    QCOMPARE(f.sync.wantedProfile(), QString());

    // Does not depend on the names, which may arrive later
    f.source->set("a");
    QCOMPARE(f.sync.wantedProfile(), QString("Day"));
    f.source->set("b");
    QCOMPARE(f.sync.wantedProfile(), QString("Night"));
    f.source->set("without profile");
    QCOMPARE(f.sync.wantedProfile(), QString());
    QCOMPARE(int(changed.count()), 3);

    json disabled = SETTINGS;
    disabled["enabled"] = false;
    f.sync.setSettings(disabled);
    f.source->set("a");
    QCOMPARE(f.sync.wantedProfile(), QString());
}

void ActivitySyncTest::toleratesMalformedSettings()
{
    Fixture f;
    f.source->set("a");
    f.sync.setSettings(nullptr);
    f.sync.setSettings({{"enabled", true}, {"profiles", 1}});
    QCOMPARE(f.sync.wantedProfile(), QString());
    f.sync.setSettings({{"enabled", true}, {"profiles", {{"a", 1}, {"b", "Night"}}}});
    QCOMPARE(f.sync.wantedProfile(), QString());
}

void ActivitySyncTest::savesUserChanges()
{
    Fixture f;
    f.source->setAll({{"a", "Home"}, {"b", "Work"}});
    f.source->set("a");

    QSignalSpy                  saved(&f.sync, &SyncOption::settingsChanged);
    std::unique_ptr<QWidget>    widget(f.sync.createWidget());
    const QList<ProfileBox*>    boxes = widget->findChildren<ProfileBox*>();
    QCOMPARE(int(boxes.size()), 2);

    widget->findChild<QCheckBox*>()->setChecked(true);
    boxes[0]->setCurrentIndex(boxes[0]->findData("Day"));
    boxes[1]->setCurrentIndex(boxes[1]->findData("Night"));
    QCOMPARE(int(saved.count()), 3);
    QCOMPARE(f.sync.settings(), SETTINGS);
    QCOMPARE(f.sync.wantedProfile(), QString("Day"));

    boxes[0]->setCurrentIndex(0);
    QCOMPARE(f.sync.wantedProfile(), QString());
    QCOMPARE(int(f.sync.settings()["profiles"].size()), 1);
}

void ActivitySyncTest::updatesRows()
{
    Fixture f;
    f.sync.setSettings(SETTINGS);
    std::unique_ptr<QWidget> widget(f.sync.createWidget());
    QVERIFY(!widget->isEnabled());

    f.source->setAll({{"a", "Home"}, {"b", "Work"}});
    QVERIFY(widget->isEnabled());
    QCOMPARE(int(widget->findChildren<ProfileBox*>().size()), 2);
    QCOMPARE(widget->findChildren<ProfileBox*>()[1]->currentText(), QString("Night"));

    f.actions.available << "Party";
    f.sync.profilesChanged();
    QCOMPARE(widget->findChildren<ProfileBox*>()[0]->count(), 4);

    // A removed activity keeps its setting
    f.source->setAll({{"a", "Renamed"}});
    QCOMPARE(int(widget->findChildren<ProfileBox*>().size()), 1);
    QCOMPARE(f.sync.settings(), SETTINGS);

    // The page may already be gone
    widget.reset();
    f.source->setAll({});
    f.source->set("a");
    f.sync.profilesChanged();
}

void ActivitySyncTest::worksWithoutPlatformSupport()
{
    FakeActions     actions;
    ActivitySync    sync(actions, nullptr);
    sync.setSettings(SETTINGS);
    sync.start();
    std::unique_ptr<QWidget> widget(sync.createWidget());
    QVERIFY(!widget->isEnabled());
    QCOMPARE(sync.wantedProfile(), QString());
}
