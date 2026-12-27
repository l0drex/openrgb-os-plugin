QT       += core gui widgets testlib
CONFIG   += c++17 console warn_on
CONFIG   -= app_bundle
TARGET    = tst_systemsync

include(../src/src.pri)

SOURCES += tst_accentcolorsync.cpp tst_activitysync.cpp tst_colorschemesync.cpp tst_gamemodesync.cpp tst_profilechooser.cpp main.cpp
HEADERS += tst_accentcolorsync.h tst_activitysync.h tst_colorschemesync.h tst_gamemodesync.h tst_profilechooser.h

linux {
    SOURCES += tst_kdeactivities.cpp tst_portal.cpp
    HEADERS += tst_kdeactivities.h tst_portal.h
}

# "make check" uses a private session bus, to never talk to the real portal
check.depends  = first
check.commands = QT_QPA_PLATFORM=offscreen
linux: check.commands += dbus-run-session --config-file=$$shell_quote($$PWD/session-bus.conf) --
check.commands += ./$(TARGET)
QMAKE_EXTRA_TARGETS += check
