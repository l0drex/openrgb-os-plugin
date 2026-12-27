# OpenRGB System Sync Plugin

An [OpenRGB](https://openrgb.org) plugin that syncs your RGB devices with the system.

| Sync option         | What it does                                              | Linux | Windows | macOS |
|---------------------|-----------------------------------------------------------|-------|---------|-------|
| Dark and light mode | Loads one profile in dark mode and another in light mode  | ✓     | –       | –     |

## Usage

1. Save the profiles you want to use in OpenRGB.
2. Open the *System Sync* tab, enable *Dark and light mode* and select a profile for each mode.

The profile is loaded when OpenRGB starts (overriding OpenRGB's own startup profile), and whenever
the system switches modes. Profiles you load by hand stay active until the next switch.

On Linux, the color scheme is read from the `org.freedesktop.portal.Settings` desktop portal, so a
portal backend for your desktop must be installed. "No preference" is treated as light mode, since
that is what e.g. GNOME reports for its default style.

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
it to `src/src.pri`. For dark mode, that is a `ColorSchemeSource` that calls `setCurrent()`.
Platforms without an implementation use `platform/unsupported`, which disables the option in the UI.

**Another sync option:** subclass `SyncOption` and add it to `options/SyncOptions.cpp`. Settings and UI
are picked up from there. If it needs something new from the system, add an interface and a factory to
`platform/`.

## License

GPL-2.0-or-later, like OpenRGB.
