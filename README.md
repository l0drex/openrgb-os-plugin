# OpenRGB System Sync Plugin

An [OpenRGB](https://openrgb.org) plugin that syncs your RGB devices with the system.

| Sync option         | What it does                                              | Linux | Windows | macOS |
|---------------------|-----------------------------------------------------------|-------|---------|-------|
| Dark and light mode | Loads one profile in dark mode and another in light mode  | ✓     | –       | –     |
| Accent color        | Shows the accent color of the system on all devices       | ✓     | –       | –     |

## Usage

1. Save the profiles you want to use in OpenRGB.
2. Open the *System Sync* tab, enable the options you want, and select a profile for each mode.

The options are applied when OpenRGB starts or rescans the devices (overriding OpenRGB's own startup
profile), and whenever the setting changes in the system. Profiles and colors you set by hand stay
active until then. If both options are enabled, the accent color is shown on top of the profile.

On Linux, both settings are read from the `org.freedesktop.portal.Settings` desktop portal, so a
portal backend for your desktop must be installed. "No preference" is treated as light mode, since
that is what e.g. GNOME reports for its default style. Not every desktop reports an accent color; the
tab shows what was received.

## Building

Requires OpenRGB 1.0 or newer (plugin API 5), a C++17 compiler and the Qt base development files
(Fedora: `gcc-c++ make qt6-qtbase-devel`). **Use the same Qt major version as your OpenRGB**, or it
will refuse to load the plugin; `ldd $(which openrgb) | grep Qt` shows which one that is.

```sh
mkdir build && cd build
qmake6 ..      # qmake-qt5 for Qt 5
make
```

Then install `libOpenRGBSystemSyncPlugin.so` with *Settings → Plugins → Install Plugin* in OpenRGB,
or copy it to `~/.config/OpenRGB/plugins/`.

To run the tests (needs `dbus-run-session`):

```sh
mkdir build-tests && cd build-tests
qmake6 ../tests && make check
```

## Extending

```
src/SystemSyncPlugin.*   OpenRGB entry point, the only code that uses the plugin API
src/core/                Interfaces: SyncOption, RGBActions
src/options/             The sync options, platform independent
src/platform/            Platform.h declares what options need from the system,
                         one subdirectory per platform implements it
```

**Another platform:** implement the factories of `platform/Platform.h` in a new subdirectory and add
it to `src/src.pri`. These return a `ColorSchemeSource` and an `AccentColorSource`, which call
`setCurrent()` when the setting changes; return `nullptr` for what the platform does not have.
Platforms without an implementation use `platform/unsupported`, which disables the options in the UI.

**Another sync option:** subclass `SyncOption` and add it to `options/SyncOptions.cpp`. Settings and UI
are picked up from there. If it needs something new from the system, add an interface and a factory to
`platform/`.

## License

GPL-2.0-or-later, like OpenRGB.
