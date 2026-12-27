// SPDX-License-Identifier: GPL-2.0-or-later

#include "tst_accentcolorsync.h"

#include <QFloat16> // Qt 5 test headers need the complete type with recent compilers
#include <QCheckBox>
#include <QSignalSpy>
#include <QTest>

#include "options/AccentColorSync.h"

using nlohmann::json;

namespace
{
    struct FakeActions : RGBActions
    {
        QStringList         colors;
        QStringList         targets;
        std::vector<Device> available {{"k", "Keyboard"}, {"m", "Mouse"}};

        QStringList profiles() const override               { return {}; }
        bool        loadProfile(const QString&) override    { return false; }
        std::vector<Device> devices() const override        { return available; }
        void        setColor(const QColor& color, const QStringList& devices) override
        {
            colors << color.name();
            targets = devices;
        }
    };

    struct FakeSource : AccentColorSource
    {
        void start() override           {}
        void set(const QColor& color)   { setCurrent(color); }
    };

    const json SETTINGS = {{"enabled", true}, {"excluded_devices", json::array()}};

    struct Fixture
    {
        FakeActions     actions;
        FakeSource*     source = new FakeSource();
        AccentColorSync sync { actions, std::unique_ptr<AccentColorSource>(source) };
    };
}

void AccentColorSyncTest::followsAccentColor()
{
    Fixture f;
    f.sync.setSettings(SETTINGS);
    QCOMPARE(f.sync.settings(), SETTINGS);

    f.source->set(Qt::red);
    f.source->set(Qt::red);
    f.source->set(QColor());
    f.source->set(Qt::blue);
    QCOMPARE(f.actions.colors, QStringList({"#ff0000", "#0000ff"}));
}

void AccentColorSyncTest::doesNothingWhenDisabled()
{
    Fixture f;
    f.sync.setSettings({{"enabled", "yes"}});
    f.source->set(Qt::red);
    f.sync.profileLoaded();
    f.sync.devicesChanged();
    QVERIFY(f.actions.colors.isEmpty());
}

void AccentColorSyncTest::reappliesWhenReplaced()
{
    Fixture f;
    f.sync.setSettings(SETTINGS);
    f.sync.profileLoaded();
    QVERIFY(f.actions.colors.isEmpty());

    f.source->set(Qt::red);
    f.sync.profileLoaded();
    f.sync.devicesChanged();
    QCOMPARE(int(f.actions.colors.size()), 3);
}

void AccentColorSyncTest::savesAndAppliesUserChanges()
{
    Fixture f;
    f.source->set(Qt::red);

    QSignalSpy               saved(&f.sync, &SyncOption::settingsChanged);
    std::unique_ptr<QWidget> widget(f.sync.createWidget());
    widget->findChild<QCheckBox*>()->setChecked(true);

    QCOMPARE(int(saved.count()), 1);
    QCOMPARE(f.sync.settings(), SETTINGS);
    QCOMPARE(f.actions.colors, QStringList("#ff0000"));
}

void AccentColorSyncTest::worksWithoutPlatformSupport()
{
    FakeActions     actions;
    AccentColorSync sync(actions, nullptr);
    sync.setSettings(SETTINGS);
    sync.start();
    sync.devicesChanged();
    std::unique_ptr<QWidget> widget(sync.createWidget());
    QVERIFY(!widget->isEnabled());
    QVERIFY(actions.colors.isEmpty());
}

void AccentColorSyncTest::skipsDeselectedDevices()
{
    Fixture f;
    f.sync.setSettings({{"enabled", true}, {"excluded_devices", {"m", 5}}});
    f.source->set(Qt::red);
    QCOMPARE(f.actions.targets, QStringList("k"));

    // New devices are selected
    f.actions.available.push_back({"h", "Headset"});
    f.sync.devicesChanged();
    QCOMPARE(f.actions.targets, QStringList({"k", "h"}));

    f.actions.colors.clear();
    f.actions.available = {{"m", "Mouse"}};
    f.sync.devicesChanged();
    QVERIFY(f.actions.colors.isEmpty());

    f.sync.setSettings({{"enabled", true}, {"excluded_devices", 1}});
    QCOMPARE(f.sync.settings(), SETTINGS);
}

void AccentColorSyncTest::selectsDevices()
{
    Fixture     f;
    QSignalSpy  released(&f.sync, &SyncOption::devicesReleased);
    f.source->set(Qt::red);

    std::unique_ptr<QWidget> widget(f.sync.createWidget());
    // The first one enables the option
    const auto boxes = [&widget]() { return widget->findChildren<QCheckBox*>(); };
    QCOMPARE(int(boxes().size()), 3);

    boxes()[2]->setChecked(false);
    QVERIFY(released.isEmpty());
    boxes()[0]->setChecked(true);
    QCOMPARE(f.actions.targets, QStringList("k"));

    boxes()[2]->setChecked(true);
    QCOMPARE(f.actions.targets, QStringList({"k", "m"}));
    boxes()[1]->setChecked(false);
    QCOMPARE(int(released.count()), 1);

    // The mouse is gone, and the keyboard stays deselected
    f.actions.available = {{"k", "Keyboard"}, {"h", "Headset"}};
    f.sync.devicesChanged();
    QCOMPARE(boxes()[1]->text(), QString("Keyboard"));
    QVERIFY(!boxes()[1]->isChecked());
    QVERIFY(boxes()[2]->isChecked());

    boxes()[0]->setChecked(false);
    QCOMPARE(int(released.count()), 2);

    f.actions.available.clear();
    f.sync.devicesChanged();
    QCOMPARE(int(boxes().size()), 1);
}
