// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>

/// Tests against a fake portal. Needs a private session bus, see tests.pro.
class PortalTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void readsAndFollows();
    void fallsBackToRead();
    void survivesMissingAndRestartedPortal();
    void ignoresOutdatedRead();
    void readsAccentColor();
    void followsGameMode();
};
