# OpenRGB System Sync Plugin

An [OpenRGB](https://openrgb.org) plugin that syncs your RGB devices with the system.

| Sync option         | What it does                                              | Linux | Windows | macOS |
|---------------------|-----------------------------------------------------------|-------|---------|-------|
| Game mode           | Loads a profile while a game is running                   | ✓     | –       | –     |
| Activity            | Loads a different profile for each KDE Plasma activity    | ✓     | –       | –     |
| Dark and light mode | Loads one profile in dark mode and another in light mode  | ✓     | –       | –     |
| Accent color        | Shows the accent color of the system on selected devices  | ✓     | –       | –     |

## Usage

1. Save the profiles you want to use in OpenRGB.
2. Open the *System Sync* tab, enable the options you want, and select a profile for each mode.

The options are applied when OpenRGB starts or rescans the devices (overriding OpenRGB's own startup
profile), and whenever the setting changes in the system. Profiles and colors you set by hand stay
active until then.

If several enabled options select a profile, the one furthest up in the tab wins. The accent color is
shown on top of any profile, on the devices you select. Devices you connect later are selected, too.

*Game mode* follows [Feral GameMode](https://github.com/FeralInteractive/gamemode), so it only notices
games that use it, for example those started with `gamemoderun`. When the game ends, the *otherwise*
profile is loaded. Without one, the options below decide; if they do not select a profile either, the
game profile stays.

On Linux, everything except activities is read from the desktop portals (`org.freedesktop.portal.Settings` and, for game
mode, `org.freedesktop.portal.GameMode` version 4), so a portal backend for your desktop must be
installed. "No preference" is treated as light mode, since
that is what e.g. GNOME reports for its default style. Not every desktop reports an accent color; the
tab shows what was received.

Activities only exist in KDE Plasma and have no portal, so they are read from Plasma's activity manager.
The Flatpak of OpenRGB needs permission for that:

```sh
flatpak override --user --talk-name=org.kde.ActivityManager org.openrgb.OpenRGB
```

## Building

Requires OpenRGB 1.0 or newer (plugin API 5), a C++17 compiler and the Qt base development files
(Fedora: `gcc-c++ make qt6-qtbase-devel`). **Use the same Qt major version as your OpenRGB**, or it
will refuse to load the plugin; `ldd $(which openrgb) | grep Qt` shows which one that is.

```sh
mkdir build && cd build
qmake6 ..      # qmake-qt5 for Qt 5
make
```

For the Flatpak of OpenRGB, build with the KDE SDK of the runtime it uses instead. A plugin that was
built with a newer Qt does not load. `flatpak info org.openrgb.OpenRGB` shows the runtime version, e.g.
6.10:

```sh
flatpak install org.kde.Sdk//6.10
flatpak run --command=sh --filesystem="$PWD" --cwd="$PWD" org.kde.Sdk//6.10 \
    -c "mkdir -p build && cd build && qmake6 .. && make"
```

Then install `libOpenRGBSystemSyncPlugin.so` with *Settings → Plugins → Install Plugin* in OpenRGB,
or copy it to `~/.config/OpenRGB/plugins/`
(Flatpak: `~/.var/app/org.openrgb.OpenRGB/config/OpenRGB/plugins/`).

To run the tests (needs `dbus-run-session`):

```sh
mkdir build-tests && cd build-tests
qmake6 ../tests && make check
```

## Extending

```
src/SystemSyncPlugin.*   OpenRGB entry point, the only code that uses the plugin API
src/core/                Interfaces (SyncOption, RGBActions) and what options share
src/options/             The sync options, platform independent
src/platform/            Platform.h declares what options need from the system,
                         one subdirectory per platform implements it
```

**Another platform:** implement the factories of `platform/Platform.h` in a new subdirectory and add
it to `src/src.pri`. Each returns a source, which calls its setter when the system changes; return
`nullptr` for what the platform does not have.
Platforms without an implementation use `platform/unsupported`, which disables the options in the UI.

**Another sync option:** subclass `SyncOption` and add it to `options/SyncOptions.cpp`. Settings and UI
are picked up from there. An option that loads profiles overrides `wantedProfile()`; the order in that
file is the priority. If it needs something new from the system, add an interface and a factory to
`platform/`.

## License

GPL-2.0-or-later, like OpenRGB.
