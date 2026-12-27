# OpenRGB System Sync Plugin

QT       += core gui widgets
TEMPLATE  = lib
CONFIG   += plugin c++17 warn_on
TARGET    = OpenRGBSystemSyncPlugin

PLUGIN_VERSION = 0.1.0
PLUGIN_URL     = https://github.com/l0drex/openrgb-os-plugin
GIT_COMMIT_ID  = $$system(git -C $$shell_quote($$PWD) rev-parse --short HEAD 2>$$QMAKE_SYSTEM_NULL_DEVICE)

# metadata.json is what OpenRGB reads before loading the library
QMAKE_SUBSTITUTES += metadata.json.in
INCLUDEPATH       += $$OUT_PWD
DEFINES           += PLUGIN_VERSION=\\\"$$PLUGIN_VERSION\\\" GIT_COMMIT_ID=\\\"$$GIT_COMMIT_ID\\\" PLUGIN_URL=\\\"$$PLUGIN_URL\\\"

include(src/src.pri)

HEADERS += src/SystemSyncPlugin.h
SOURCES += src/SystemSyncPlugin.cpp

unix:!macx {
    isEmpty(PREFIX): PREFIX = /usr
    target.path = $$PREFIX/lib/openrgb/plugins
    INSTALLS   += target
}
