// SPDX-License-Identifier: GPL-2.0-or-later

#include "tst_profilechooser.h"

#include <QFloat16> // Qt 5 test headers need the complete type with recent compilers
#include <QTest>

#include "core/ProfileChooser.h"
#include "core/SyncOption.h"

namespace
{
    struct FakeActions : RGBActions
    {
        QStringList loaded;

        QStringList profiles() const override                   { return {}; }
        bool        loadProfile(const QString& name) override   { loaded << name; return true; }
        std::vector<Device> devices() const override { return {}; }
        void        setColor(const QColor&, const QStringList&) override {}
    };

    struct FakeOption : SyncOption
    {
        QString wanted;

        QString         id() const override                         { return "fake"; }
        QString         title() const override                      { return "Fake"; }
        nlohmann::json  settings() const override                   { return {}; }
        void            setSettings(const nlohmann::json&) override {}
        void            start() override                            {}
        QWidget*        createWidget() override                     { return nullptr; }
        QString         wantedProfile() const override              { return wanted; }

        void want(const QString& profile)
        {
            wanted = profile;
            emit wantedProfileChanged();
        }
    };

    struct Fixture
    {
        FakeActions     actions;
        FakeOption      first;
        FakeOption      second;
        ProfileChooser  chooser { actions };

        Fixture()
        {
            chooser.add(&first);
            chooser.add(&second);
        }
    };
}

void ProfileChooserTest::prefersEarlierOptions()
{
    Fixture f;
    f.second.want("Night");
    f.first.want("Work");
    // Has to wait until the first option does not want a profile anymore
    f.second.want("Day");
    QCOMPARE(f.actions.loaded, QStringList({"Night", "Work"}));

    f.first.want("");
    QCOMPARE(f.actions.loaded, QStringList({"Night", "Work", "Day"}));
}

void ProfileChooserTest::loadsOnlyChanges()
{
    Fixture f;
    f.first.want("Work");
    f.first.want("Work");
    f.second.want("Work");
    f.first.want("");
    QCOMPARE(f.actions.loaded, QStringList("Work"));

    f.second.want("");
    f.second.want("Work");
    QCOMPARE(f.actions.loaded, QStringList({"Work", "Work"}));
}

void ProfileChooserTest::reloads()
{
    Fixture f;
    f.chooser.reload();
    QVERIFY(f.actions.loaded.isEmpty());

    f.first.want("Work");
    f.chooser.reload();
    QCOMPARE(f.actions.loaded, QStringList({"Work", "Work"}));

    emit f.second.devicesReleased();
    QCOMPARE(int(f.actions.loaded.size()), 3);
}
