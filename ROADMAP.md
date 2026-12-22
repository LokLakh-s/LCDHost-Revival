# Roadmap

This roadmap describes where the LCDHost revival is heading. It is a plan,
not a promise: priorities can change, and contributions on any item are
welcome (open an issue first for larger items so that work is not
duplicated).

Legend: ✅ done · 🚧 in progress · ⬜ planned

## Phase 0: Revival (done)

- ✅ Build again on Windows (current MSVC and Windows SDK) and Linux with Qt 5.15.
- ✅ Continuous integration on Linux and Windows (and macOS since 0.5.0), with
  a headless smoke test and downloadable builds.
- ✅ Fix startup crash and crashes when the selection is cleared.
- ✅ Fix plugin loading on Linux and install the bundled layouts on first run.
- ✅ Remove the insecure online update mechanism (unsigned downloads over HTTP).
- ✅ Remove integrations with discontinued software (Fraps, classic RivaTuner,
  EVEREST, ATITrayTools, Sidebar gadgets, online lyrics services).
- ✅ Contributor documentation, issue templates and this roadmap.

## Phase 1: Modern toolchain

- ✅ **Port to Qt 6** (6.8 or later) and drop Qt 4/5 code paths. CI builds
  with Qt 6.11 on Linux and Qt 6.10 on Windows, until aqtinstall supports the
  new Qt 6.11+ repository layout for Windows.
- ✅ Replace the remaining deprecated Qt APIs reported by the compiler, and
  remove (or port to `QOpenGLWidget`) the OpenGL rendering path, which has
  been disabled at build time since the original project.
- ✅ **Move the build from qmake to CMake**, the build system recommended for
  Qt 6, and remove the custom qmake feature machinery.
- ✅ **Replace outdated bundled libraries** with current upstream versions,
  obtained through the system package manager on Linux and at pinned,
  checksummed versions on Windows:
  - ✅ libusbx 1.0.15 → libusb, signal11 HIDAPI → libusb/hidapi.
  - ✅ TagLib 1.7 → TagLib 2, and drop the bundled zlib 1.2.5 (known
    vulnerabilities).
- ✅ Replace in-house helpers with Qt equivalents: `codeleap/json` →
  `QJsonDocument`.
- ✅ DataViewer: stop using a layout-provided string as a `printf` format.
- ✅ **Stop redistributing proprietary SDKs**: let developers point the build
  to their own copy and make the dependent features optional.
  - ✅ Logitech LCD SDK: removed in 0.3.0; `LgLcdMan` is built only with
    `LGLCD_SDK_DIR` and is no longer in the releases.
  - ✅ iTunes COM SDK (Now Playing): removed; iTunes is driven through its
    automation interface by member names, and its events are found in its
    type library at run time.
- ✅ Target Windows 10 or later (required by Qt 6) and remove Windows XP era
  workarounds.
- ✅ Clean up compiler warnings and keep the build warning-free in CI.

## Phase 2: Repair broken features

- ✅ **Weather**: replace the defunct Yahoo Weather API with
  [Open-Meteo](https://open-meteo.com/) (free, no API key).
- ✅ **RSS and web pages** (WebKit plugin): follow every kind of HTTP
  redirect, report network errors, resolve relative URLs, read Atom feeds,
  and make page capture reliable with Qt WebEngine (animated and
  JavaScript-driven pages).
- ✅ **Now Playing**: use the operating system media APIs (✅ Windows System
  Media Transport Controls, ✅ MPRIS on Linux, where the plugin now builds with
  this player only) so that any modern player works,
  instead of per-player window hacks that broke over time (Spotify, iTunes /
  Apple Music). ✅ Support the VLC web interface password. ✅ The "MSN Now
  Playing" message receiver stays for older players, and can be turned off.
- 🚧 **TeamSpeak**: ✅ send the ClientQuery API key required since TeamSpeak
  3.1.3 (tested in CI against a fake ClientQuery server); ✅ TeamSpeak 5 and
  6, which replaced ClientQuery with the Remote Apps API (JSON over a local
  WebSocket, port 5899 by default, and LCDHost must be approved in the
  client), tested in CI against a fake TeamSpeak; ⬜ confirm it with a real
  TeamSpeak 5 or 6.
- ✅ **Monitoring**: support the current HWiNFO shared memory interface
  (`HWiNFO_SENS_SM2`) and re-check the other sources (AIDA64, MSI Afterburner,
  CoreTemp, GPU-Z, SpeedFan; SpeedFan is no longer developed and its
  interface has not changed).
- ✅ **DataViewer**: support 64-bit processes (and 32-bit ones from the 64-bit
  LCDHost).
- ✅ Re-check Mailcount and DriveStats on current Windows versions (code
  review): DriveStats reads `IOCTL_DISK_PERFORMANCE`, whose counters are
  always on since Windows Vista; Mailcount reads `SHGetUnreadMailCount`,
  which only counts the mail programs that report to Windows. Both still
  need a tester.

## Phase 3: A free driver for Logitech LCDs

Goal: LCDHost works as a complete FOSS alternative to Logitech Gaming Software
and G HUB for the LCD keyboards and speakers, with no proprietary component.
See [docs/HARDWARE.md](docs/HARDWARE.md) for the current setup steps.

- ✅ Document device setup per operating system and ship udev rules for Linux
  (`packaging/linux/70-lcdhost.rules`).
- ✅ **Windows: install the G19 driver from LCDHost.** *Install driver* and
  *Remove driver* in the settings of the G19 plugin run
  `LCDHostDriverSetup.exe`, an elevated helper built on
  [libwdi](https://github.com/pbatard/libwdi) (LGPL v3) that binds the inbox
  WinUSB driver to the G19 display interface only (`MI_00`), and removes the
  driver package and its certificate again. The CI installs and removes it
  on every Windows build; it still has to be confirmed with a real G19.
- ✅ **Use upstream libusb and hidapi**: system packages on Linux
  (pkg-config), official binaries at pinned versions on Windows, instead of
  the 2013-era copies.
- ✅ **Keys as layout inputs**: G-keys, M-keys, light key and LCD buttons of
  the G19 (through its HID interface, whatever the state of the display),
  G13, G15, G15 v2, G510 and Z-10, with the LCD button names of the Logitech
  LCD SDK plugin.
- ✅ **Backlight** with the right report for each keyboard: colour on the
  G13, G19 and G510, level on the G11 and G15 (the G510 and G15 were sent the
  G13 report before).
- ✅ Make the proprietary Logitech LCD SDK plugin (`LgLcdMan`) optional: the
  SDK is no longer in the repository, and like every plugin it stays off
  until loaded in the Plugins tab.
- ✅ **Clear messages** in the settings of the Logitech plugins: device not
  connected, ready or in use, driver or udev rules missing, device used by
  another program or by LGS, LCD interface not recognized.
- 🚧 **Linux packages** that install the udev rules:
  - ✅ An AppImage (Qt included), and *Install udev rules* / *Remove udev
    rules* in the settings of the Logitech plugins (with `pkexec`).
  - ⬜ Flatpak and distribution packages, once distributions ship Qt 6.11.
- ⬜ Confirm the keys, backlight and LCD of each device with their owners
  (see Phase 4), including the order of the G510 LCD keys.

## Phase 4: Hardware and platforms

- ⬜ **Hardware validation** with G13, G15, G19, G510 and Z10 owners (see the
  hardware test report issue form).
- 🚧 **Generic displays**: output drivers for non-Logitech screens. ✅ A
  network display: frames on a web page of the local network (and as PNG,
  JPEG or MJPEG for an ESP32 or a Raspberry Pi), behind an access code;
  ✅ the small USB screens sold for PC cases that use the "revision A"
  protocol (Turing Smart Screen 3.5", UsbMonitor 3.5", 5" and 7"), tested in
  CI against a fake screen; ⬜ confirm them with an owner; ⬜ the other
  protocols of these screens (Turing 2.1", 5" and 8.8", XuanFang, Kipye,
  WeAct), if owners ask for them.
- 🚧 **macOS**: ✅ an application for Apple silicon and Intel, built by the
  CI and started there on an Intel Mac, not signed with an Apple developer
  account; ⬜ confirm it on Apple silicon, and with a Logitech device; ⬜ Now Playing, which finds no
  player there (macOS has no public interface to read what other
  applications play).

## Phase 5: Releases and quality

- ✅ Releases built and published by the CI from a version tag, with the
  changelog as release notes and SHA-256 checksums.
- ✅ A Windows installer: per user, without administrator rights (NSIS),
  tested by the CI (install, upgrade, uninstall).
- ✅ An optional, safe update notifier: check GitHub releases over HTTPS and
  tell the user, never download or run code automatically (offered in the
  welcome window, setting in the System tab).
- ✅ Automated tests for layout loading and saving, setup items and plugin
  loading: the CI loads and saves every bundled and test layout twice, with
  all plugins, and checks that no setting is lost or changed.
- ✅ Ask for confirmation before a layout launches a program (Cursor plugin
  actions).
- ✅ User documentation: [layout editor guide](docs/LAYOUT_EDITOR.md),
  [plugin reference](docs/PLUGINS.md).
- ✅ Translations of the user interface: French, German and Spanish, written
  by AI and awaiting review by native speakers ([guide](docs/TRANSLATING.md)).
