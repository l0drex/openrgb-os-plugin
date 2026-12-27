// SPDX-License-Identifier: GPL-2.0-or-later

#include "tst_colorschemesync.h"

#include <QFloat16> // Qt 5 test headers need the complete type with recent compilers
#include <QComboBox>
#include <QGroupBox>
#include <QSignalSpy>
#include <QTest>

#include "options/ColorSchemeSync.h"

using nlohmann::json;

namespace
{
    struct FakeActions : RGBActions
    {
        QStringList available { "Day", "Night" };
        QStringList loaded;

        QStringList profiles() const override               { return available; }
        bool        loadProfile(const QString& name) override { loaded << name; return true; }
        void        setColor(const QColor&) override        {}
    };

    struct FakeSource : ColorSchemeSource
    {
        void start() override               {}
        void set(ColorScheme scheme)        { setCurrent(scheme); }
    };

    const json SETTINGS = {{"enabled", true}, {"dark_profile", "Night"}, {"light_profile", "Day"}};

    struct Fixture
    {
        FakeActions     actions;
        FakeSource*     source = new FakeSource();
        ColorSchemeSync sync { actions, std::unique_ptr<ColorSchemeSource>(source) };
    };
}

void ColorSchemeSyncTest::switchesProfiles()
{
    Fixture f;
    f.sync.setSettings(SETTINGS);
    QCOMPARE(f.sync.settings(), SETTINGS);

    f.source->set(ColorScheme::Dark);
    f.source->set(ColorScheme::Dark);
    f.source->set(ColorScheme::Light);
    f.source->set(ColorScheme::Dark);
    f.source->set(ColorScheme::NoPreference);

    QCOMPARE(f.actions.loaded, QStringList({"Night", "Day", "Night", "Day"}));
}

void ColorSchemeSyncTest::doesNothingWhenDisabled()
{
    Fixture f;
    json settings = SETTINGS;
    settings["enabled"] = false;
    f.sync.setSettings(settings);
    f.source->set(ColorScheme::Dark);
    QVERIFY(f.actions.loaded.isEmpty());
}

void ColorSchemeSyncTest::doesNothingWithoutProfile()
{
    Fixture f;
    f.sync.setSettings({{"enabled", true}, {"dark_profile", "Night"}});
    f.source->set(ColorScheme::Light);
    QVERIFY(f.actions.loaded.isEmpty());
}

void ColorSchemeSyncTest::toleratesMalformedSettings()
{
    Fixture f;
    f.sync.setSettings(nullptr);
    f.sync.setSettings(json::array({1, 2}));
    f.sync.setSettings({{"enabled", "yes"}, {"dark_profile", 5}});
    f.source->set(ColorScheme::Dark);
    QVERIFY(f.actions.loaded.isEmpty());
}

void ColorSchemeSyncTest::savesAndAppliesUserChanges()
{
    Fixture f;
    f.source->set(ColorScheme::Dark);

    QSignalSpy                  saved(&f.sync, &SyncOption::settingsChanged);
    std::unique_ptr<QWidget>    widget(f.sync.createWidget());
    QGroupBox*                  group = qobject_cast<QGroupBox*>(widget.get());
    const QList<QComboBox*>     boxes = widget->findChildren<QComboBox*>();
    QVERIFY(group);
    QCOMPARE(int(boxes.size()), 2);

    group->setChecked(true);
    QVERIFY(f.actions.loaded.isEmpty());

    boxes[0]->setCurrentIndex(boxes[0]->findData("Night"));
    QCOMPARE(f.actions.loaded, QStringList("Night"));

    // Light mode is not active
    boxes[1]->setCurrentIndex(boxes[1]->findData("Day"));
    QCOMPARE(f.actions.loaded, QStringList("Night"));

    QCOMPARE(int(saved.count()), 3);
    QCOMPARE(f.sync.settings(), SETTINGS);
}

void ColorSchemeSyncTest::keepsMissingProfile()
{
    Fixture f;
    f.sync.setSettings(SETTINGS);
    std::unique_ptr<QWidget> widget(f.sync.createWidget());
    QComboBox* dark = widget->findChildren<QComboBox*>().first();

    f.actions.available = QStringList("Day");
    f.sync.profilesChanged();
    QCOMPARE(dark->currentData().toString(), QString("Night"));
    QCOMPARE(f.sync.settings(), SETTINGS);

    f.actions.available << "Night" << "Party";
    f.sync.profilesChanged();
    QCOMPARE(dark->currentText(), QString("Night"));
    QCOMPARE(dark->count(), 4);

    // The page may already be gone
    widget.reset();
    f.sync.profilesChanged();
    f.source->set(ColorScheme::Dark);
}

void ColorSchemeSyncTest::worksWithoutPlatformSupport()
{
    FakeActions     actions;
    ColorSchemeSync sync(actions, nullptr);
    sync.setSettings(SETTINGS);
    sync.start();
    std::unique_ptr<QWidget> widget(sync.createWidget());
    QVERIFY(!widget->isEnabled());
    QVERIFY(actions.loaded.isEmpty());
}

void ColorSchemeSyncTest::reappliesAfterRescan()
{
    Fixture f;
    f.sync.setSettings(SETTINGS);
    f.sync.devicesChanged(true);
    QVERIFY(f.actions.loaded.isEmpty());

    f.source->set(ColorScheme::Dark);
    f.sync.devicesChanged(false);
    QCOMPARE(f.actions.loaded, QStringList("Night"));
    f.sync.devicesChanged(true);
    QCOMPARE(f.actions.loaded, QStringList({"Night", "Night"}));
}
