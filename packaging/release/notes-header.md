> Hardware support has not been confirmed on real devices yet. If you own a G13, G15, G19, G510 or Z-10, a [hardware test report](https://github.com/LokLakh-s/LCDHost-Revival/issues/new/choose) helps a lot.

## Downloads

- **Windows 10/11 (x64), installer**: `LCDHost-@VERSION@-windows-x64-setup.exe`. It needs no administrator rights: it installs LCDHost for your account, with a Start menu shortcut and, if you keep the option, a start with Windows, and replaces an earlier version installed with it. Uninstall it from the installed apps of Windows; your layouts and settings stay.
- **Windows 10/11 (x64), archive**: `LCDHost-@VERSION@-windows-x64.zip`. Unzip it anywhere and run `bin\LCDHost.exe`.
- Both Windows downloads include the Qt and C++ runtimes, libusb and hidapi.
- **Linux (x64), AppImage**: `LCDHost-@VERSION@-x86_64.AppImage`. Make it executable (`chmod +x`) and run it; if your system lacks FUSE, run it with `--appimage-extract-and-run`. Qt and hidapi are included; libusb 1.0 comes from your system, as AppImages expect (package `libusb-1.0-0` on Debian and Ubuntu, `libusb1` on Fedora). For the Logitech devices, click *Install udev rules* in the settings of a Logitech plugin.
- **Linux (x64), archive**: `LCDHost-@VERSION@-linux-x64.tar.gz`. Extract it and run `bin/LCDHost`. Qt is **not** bundled: install Qt 6.11 or later (Core, Gui, Widgets, Network, Xml and WebEngine) from your distribution or the Qt installer, and the libusb 1.0 and hidapi (hidraw) libraries from your distribution.
- **macOS 13 or later (Apple silicon and Intel)**: `LCDHost-@VERSION@-macos.zip`. Unzip it and move `LCDHost.app` to your Applications folder. It is not signed with an Apple developer account, so macOS blocks its first opening: open it once, close the warning, then click *Open Anyway* in *System Settings > Privacy & Security* (on macOS 13 and 14, you can also Control-click it and choose *Open*). Qt, libusb and hidapi are included. This version has only run on an Intel build machine so far: tell us how it goes on your Mac.
- `SHA256SUMS`: checksums of the files above (`sha256sum -c SHA256SUMS`).

Logitech LCDs need a one-time setup: see [docs/HARDWARE.md](https://github.com/LokLakh-s/LCDHost-Revival/blob/v@VERSION@/docs/HARDWARE.md).
