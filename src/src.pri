# Everything except the OpenRGB entry point; shared with the tests.

INCLUDEPATH += $$PWD $$PWD/../third_party/openrgb

HEADERS += \
    $$PWD/core/RGBActions.h \
    $$PWD/core/SyncOption.h \
    $$PWD/options/ColorSchemeSync.h \
    $$PWD/options/SyncOptions.h \
    $$PWD/platform/ColorSchemeSource.h \
    $$PWD/platform/Platform.h \
    $$PWD/ui/SyncPage.h

SOURCES += \
    $$PWD/options/ColorSchemeSync.cpp \
    $$PWD/options/SyncOptions.cpp \
    $$PWD/ui/SyncPage.cpp

# Each platform provides one implementation of platform/Platform.h
linux {
    QT      += dbus
    HEADERS += $$PWD/platform/linux/PortalColorSchemeSource.h
    SOURCES += $$PWD/platform/linux/PortalColorSchemeSource.cpp \
               $$PWD/platform/linux/PlatformLinux.cpp
} else {
    SOURCES += $$PWD/platform/unsupported/PlatformUnsupported.cpp
}
