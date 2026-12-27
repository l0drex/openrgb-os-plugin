// SPDX-License-Identifier: GPL-2.0-or-later

#include "tst_accentcolorsync.h"

#include <QFloat16> // Qt 5 test headers need the complete type with recent compilers
#include <QGroupBox>
#include <QSignalSpy>
#include <QTest>

#include "options/AccentColorSync.h"

using nlohmann::json;

namespace
{
    struct FakeActions : RGBActions
    {
        QStringList colors;

        QStringList profiles() const override               { return {}; }
        bool        loadProfile(const QString&) override    { return false; }
        void        setColor(const QColor& color) override  { colors << color.name(); }
    };

    struct FakeSource : AccentColorSource
    {
        void start() override           {}
        void set(const QColor& color)   { setCurrent(color); }
    };

    const json SETTINGS = {{"enabled", true}};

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
    f.sync.devicesChanged(true);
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
    f.sync.devicesChanged(false);
    QCOMPARE(int(f.actions.colors.size()), 3);
}

void AccentColorSyncTest::savesAndAppliesUserChanges()
{
    Fixture f;
    f.source->set(Qt::red);

    QSignalSpy               saved(&f.sync, &SyncOption::settingsChanged);
    std::unique_ptr<QWidget> widget(f.sync.createWidget());
    qobject_cast<QGroupBox*>(widget.get())->setChecked(true);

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
    sync.devicesChanged(true);
    std::unique_ptr<QWidget> widget(sync.createWidget());
    QVERIFY(!widget->isEnabled());
    QVERIFY(actions.colors.isEmpty());
}
