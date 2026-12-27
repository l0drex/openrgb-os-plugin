# Everything except the OpenRGB entry point; shared with the tests.

INCLUDEPATH += $$PWD $$PWD/../third_party/openrgb

HEADERS += \
    $$PWD/core/ProfileChooser.h \
    $$PWD/core/RGBActions.h \
    $$PWD/core/Settings.h \
    $$PWD/core/SyncOption.h \
    $$PWD/options/AccentColorSync.h \
    $$PWD/options/ActivitySync.h \
    $$PWD/options/ColorSchemeSync.h \
    $$PWD/options/GameModeSync.h \
    $$PWD/options/SyncOptions.h \
    $$PWD/platform/AccentColorSource.h \
    $$PWD/platform/ActivitySource.h \
    $$PWD/platform/ColorSchemeSource.h \
    $$PWD/platform/GameModeSource.h \
    $$PWD/platform/Platform.h \
    $$PWD/ui/OptionBox.h \
    $$PWD/ui/ProfileBox.h \
    $$PWD/ui/SyncPage.h

SOURCES += \
    $$PWD/core/ProfileChooser.cpp \
    $$PWD/options/AccentColorSync.cpp \
    $$PWD/options/ActivitySync.cpp \
    $$PWD/options/ColorSchemeSync.cpp \
    $$PWD/options/GameModeSync.cpp \
    $$PWD/options/SyncOptions.cpp \
    $$PWD/ui/OptionBox.cpp \
    $$PWD/ui/ProfileBox.cpp \
    $$PWD/ui/SyncPage.cpp

# Each platform provides one implementation of platform/Platform.h
linux {
    QT      += dbus
    HEADERS += $$PWD/platform/linux/KdeActivitySource.h \
               $$PWD/platform/linux/PortalGameModeSource.h \
               $$PWD/platform/linux/PortalSetting.h \
               $$PWD/platform/linux/PortalSources.h
    SOURCES += $$PWD/platform/linux/KdeActivitySource.cpp \
               $$PWD/platform/linux/PortalGameModeSource.cpp \
               $$PWD/platform/linux/PortalSetting.cpp \
               $$PWD/platform/linux/PortalSources.cpp \
               $$PWD/platform/linux/PlatformLinux.cpp
} else {
    SOURCES += $$PWD/platform/unsupported/PlatformUnsupported.cpp
}
