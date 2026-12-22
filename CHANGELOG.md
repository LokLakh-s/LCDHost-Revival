# Changelog

All notable changes to this project are documented in this file. The format
is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

Versions up to 0.0.38 were released by the original author; see the
[original repository](https://github.com/linkdata/LCDHost).

## [Unreleased]

## [0.5.0] - 2026-12-22

### Added

- Windows installer (`LCDHost-x.y.z-windows-x64-setup.exe`): it needs no
  administrator rights, installs LCDHost for your account with a Start menu
  shortcut and, as an option, a start with Windows (in the notification
  area), and replaces an earlier version installed with it. Uninstalling
  keeps your layouts and settings.
- macOS version (`LCDHost-x.y.z-macos.zip`): `LCDHost.app` for macOS 13 or
  later, on Apple silicon and Intel, with Qt, libusb and hidapi inside. It is
  not signed with an Apple developer account, so macOS asks to confirm its
  first opening (see the [README](README.md#getting-lcdhost)). Now Playing
  finds no player on macOS yet. The CI builds it and starts it on an Intel
  Mac; it has not been tried on Apple silicon or with a Logitech device yet.
- New versions: once a day, LCDHost can ask GitHub for its latest release
  over HTTPS and say in the System tab, and once in a notification, that a
  newer version is out, with a link to its page. It never downloads or runs
  anything. The welcome window offers it on first start (ticked), and the
  System tab turns it on or off.
- The interface in French, German and Spanish, chosen from the language of
  the system (English otherwise). These translations were written by AI and
  await review by native speakers; see
  [docs/TRANSLATING.md](docs/TRANSLATING.md) to correct them or add a
  language. Plugin settings stay in English.
- User documentation: a [layout editor guide](docs/LAYOUT_EDITOR.md) and a
  [plugin reference](docs/PLUGINS.md).
- Now Playing on Linux: the track, album art and progress of any player that
  supports MPRIS (Spotify, VLC, Rhythmbox, Elisa, web browsers...), which
  also obeys the play, pause, stop, next and previous commands. When several
  players run, the one that plays is shown. A CI test checks the reader
  against fake players.
- TeamSpeak 5 and 6: the TeamSpeak plugin also reads them, through their
  Remote Apps API (the WebSocket on port 5899), with the same elements as
  for TeamSpeak 3. The first time, TeamSpeak asks you to allow LCDHost; if
  you refuse, LCDHost no longer asks until TeamSpeak restarts or you click
  **Ask TeamSpeak again** in the plugin settings. A CI test checks it
  against a fake TeamSpeak; it still has to be confirmed with a real
  TeamSpeak 5 or 6.
- Network Display: a new output driver, a display of the size you choose
  shown on a web page of your local network (a phone, a tablet, a Raspberry
  Pi...), or read as PNG, JPEG or MJPEG images by other programs such as an
  ESP32. Off until turned on in its settings, and protected by an access
  code.
- USB Display: a new output driver for the small USB screens sold for PC
  cases that use the "revision A" protocol (Turing Smart Screen 3.5",
  UsbMonitor 3.5", 5" and 7"), with their orientation and brightness. Only
  the part of the image that changed is sent. A CI test checks the protocol
  against a fake screen; it still has to be confirmed with a real one.

### Fixed

- The help icon of a setting lights up again when the pointer is over it.
- TeamSpeak: works with TeamSpeak 3.1.3 and later, which only answer
  programs that give the API key of their ClientQuery plugin. Enter it in
  **API Key** in the settings of the TeamSpeak plugin (TeamSpeak: Tools >
  Options > Addons > ClientQuery > Settings); the key stays on your computer,
  never in a layout. The plugin waits for the saved key before connecting, and
  the settings say when TeamSpeak needs the key or refuses it.
- TeamSpeak: replies split across network packets, or mixed with
  notifications, are read correctly; joining a server is noticed at once, and
  the plugin reconnects right away when its connection is closed.
- Monitoring: HWiNFO 5 and later are read again, through their current
  shared memory interface; enable **Shared Memory Support** in the settings
  of HWiNFO (the free version turns it off after 12 hours). Sensors and
  readings have the names shown in HWiNFO, translated or renamed. Older
  versions of HWiNFO still work. A CI test checks the reader.
- Monitoring: AIDA64 power and current values appear as "Power Values" (W)
  and "Current Values" (A), and GPU-Z percentages have their 0 to 100 range
  again.
- Monitoring: the shared memory of AIDA64, MSI Afterburner, GPU-Z and
  CoreTemp is read within its bounds, so that an unexpected layout can no
  longer make LCDHost read past it.
- DataViewer: memory maps work with 64-bit programs (addresses above 4 GB,
  8-byte pointers in pointer chains) as well as with 32-bit ones, whose
  modules LCDHost, a 64-bit program itself, did not find. Text values are
  shown (they always showed "??"), and 4-byte float values are read as
  floats.
- Now Playing: VLC 2.1 and later, whose web interface requires a password:
  enter it in **VLC Password** in the player settings (it stays on your
  computer). A refused password or another HTTP error no longer counts as
  VLC answering.
- Windows error messages of Now Playing, DriveStats and LCore Reboot no
  longer risk overflowing their buffer (its size was given in bytes instead
  of characters).
- Monitoring: a graph recognises the sensor group it draws by an identifier
  that no longer cuts a 64-bit address in half.
- Now Playing: track information from foobar2000 that arrives without a
  terminating null is no longer read past its end.
- Network speed: a sample taken late scaled the bytes per second the wrong
  way, and an adapter going away gave a negative speed.
- Linux: network counters no longer wrap around every 4 GB, and "All
  available" counts the hardware adapters, without loopback and the virtual
  interfaces (bridges, containers, VPN) that repeat their traffic.

### Changed

- Now Playing: iTunes is driven through its automation interface by the
  names of its members, and its events are found in its type library at
  run time; the proprietary iTunes COM SDK headers are gone from the
  repository. Without events, LCDHost polls iTunes instead.
- Weather, Monitoring, DriveStats and Cursor read and write their data with
  Qt's JSON support; the bundled `codeleap/json` library is removed.
- Windows 10 or later is required, as for Qt 6. The network counters come
  from the IP Helper API (64-bit counters) instead of the Windows XP era
  TDI and NDIS queries; "All available" counts the hardware adapters.
- LCDHost builds with CMake instead of qmake (see the README). The CI treats
  compiler warnings as errors, on Linux and Windows, and checks that every
  bundled and test layout loads and saves without losing anything.
- Windows: the C++ runtime is included next to LCDHost, so
  `vc_redist.x64.exe` no longer has to be run (it is no longer included).
- The CPU load and network rates of the System tab use the decimal mark of
  the system's language.
- Now Playing: the receiver of the "MSN Now Playing" messages that older
  players send can be turned off in the plugin settings (it stays on by
  default), for when another program needs these messages.

### Removed

- The OpenGL rendering path, written for Qt classes that Qt 6 no longer has
  and disabled at build time since the original project.
- The qmake project files, and the DataViewer test program with the test
  layouts that read its memory: it was left out of the build and no longer
  compiled.

### Security

- Now Playing Remote Control: **Open Player** no longer starts the program
  that a layout names without your approval, as for the Cursor actions: the
  program is blocked and written to the log, and the settings of the Remote
  Control show it with an **Allow this program** button. The approval is
  stored on your computer for that program, never in the layout.

## [0.4.0] - 2026-12-22

### Added

- Now Playing (Windows 10 and later): any player that shows what it plays in
  the media overlay of Windows (Spotify, web browsers, Media Player, Apple
  Music, MusicBee...) is read through the system media sessions: title,
  artist, album, cover art, position, and the play, pause, stop, next and
  previous commands. **Read data from any player through Windows** in the
  player settings; its priority comes after the players found by name.
- RSS: Atom and RSS 1.0 feeds, besides RSS 2.0, with the author, date and
  thumbnail of each entry.

### Fixed

- Web pages, HTML and RSS bodies were blank since the move to Qt 6 (0.1.0):
  WebKitServer rejected every request (its messages ended with one byte
  where it read four), and the plugin did not start WebKitServer when it was
  not running (a signal renamed in Qt 6). A CI test now renders pages with
  WebKitServer.
- TeamSpeak: connection errors are handled again (the same renamed signal).
- RSS: a feed that cannot be read shows why ("RSS feed unavailable: ...")
  instead of "Loading RSS feed" forever, and the reason is in the log. The
  headlines stay on screen while the feed is refreshed, every kind of
  redirect is followed (except from HTTPS to HTTP), relative links are
  resolved, and a request gives up after 30 seconds.
- RSS: the title or link of an image inside an item no longer replaces those
  of the item.
- Web pages, HTML and RSS bodies: pages are drawn even when the WebKitServer
  window is hidden or minimized, keep being captured (pages that finish
  drawing late, animations, scripts), and HTML is loaded with its base
  address, so that relative images (such as those of the layout folder)
  appear.

### Security

- Cursor Action: a layout no longer starts programs, or opens anything other
  than a web page (`file:` links, protocol handlers), without your approval.
  The command is blocked and written to the log, and the settings of the
  action show it with an **Allow this program** button. The approval is
  stored on your computer for that exact command, never in the layout.
- RSS: **Open in browser** only opens web pages (`http`, `https`); the link
  comes from the feed.
- DataViewer: a number format from a layout or from the data read (as in
  `{=...:%.2f}`) is only used when it holds a single `%f`, `%e` or `%g`
  conversion; others (`%s`, `%n`...) could crash LCDHost or write to its
  memory, and are now ignored with a warning.
- Now Playing (Windows): the cover art is read with TagLib 2.3.2 instead of
  the bundled TagLib 1.7 and zlib 1.2.5, which were 15 years old and had
  known vulnerabilities. The `3rdParty` folder is gone.

## [0.3.0] - 2026-12-22

### Added

- Keys as layout inputs: the G-keys, M-keys, light key and LCD buttons of
  the G13, G15, G15 v2, G510 and Z-10 (Lg160x43 plugin) and the G-keys,
  M-keys and light key of the G19 (Lg320x240 plugin, through its HID
  interface). The LCD buttons have the names that the Logitech LCD SDK
  plugin used ("Softbutton 0" to "Softbutton 3"), so layouts work with both.
  Key presses are written to the log, to help hardware testers.
- Linux: an AppImage, with Qt included. **Install udev rules** and **Remove
  udev rules** in the settings of the Logitech plugins install or remove the
  LCDHost udev rules, built into LCDHost, after asking for the administrator
  password (`pkexec`).
- The settings of the Lg160x43 and LgBacklight plugins show a status, like
  the G19 plugin: devices ready or in use, missing udev rules, devices that
  cannot be opened, LCD interface not recognized, Logitech Gaming Software
  running.
- Tests: unit tests of the HID code and of the udev rules installer, and a
  run of LCDHost with simulated Logitech HID devices, in the CI.

### Changed

- New icon: the ring, disk and "D" of the original logo, redrawn as vector
  art, with a teal ring and a gold "D".
- The Logitech LCD SDK is no longer in the repository: the LgLcdMan plugin,
  which drives the LCDs through Logitech Gaming Software, is only built when
  a developer provides the SDK (`LGLCD_SDK_DIR`), and is not in the releases.
- 160×43 LCDs: LCDHost uses the HID interface or collection that declares
  the LCD report, so a G510 no longer appears once per interface, and the
  device IDs no longer depend on the HID device path.
- Lg160x43 no longer refuses to load while Logitech Gaming Software runs: the
  status says so instead.

### Fixed

- Backlight: the G510 and the G11/G15 keyboards were sent the colour report
  of the G13; they now get their own (colour on the G510, off, dim or bright
  on the G11 and G15), with the size that the device declares.
- Backlight: each keyboard is listed once, the colour set is remembered, and
  changing the poll interval no longer starts an extra timer.
- G19: the first LCD key used the input item 0, which the plugin API forbids.
- HID: a device that gets the path of an unplugged one (Linux reuses hidraw
  numbers) is no longer mistaken for it.

## [0.2.0] - 2026-10-31

### Added

- Windows: **Install driver** and **Remove driver** in the settings of the
  G19 plugin (Lg320x240) install or remove Microsoft's WinUSB driver on the
  display interface of the G19, so Zadig is no longer needed. They run the
  new `LCDHostDriverSetup.exe`, built on libwdi, which asks for administrator
  rights. The driver can be installed before the G19 is plugged in.
- G19: the plugin settings show whether LCDHost can use the G19 and, if not,
  why (not connected, WinUSB driver missing, no permission, display used by
  another program). The G19 is offered in the Output tab only once LCDHost
  can use it.
- Releases: pushing a version tag makes the CI publish a GitHub release
  with the Windows and Linux archives, SHA-256 checksums and the
  changelog section as notes.

### Changed

- libusb and hidapi are no longer bundled: LCDHost uses current upstream
  versions (system packages on Linux; libusb 1.0.30 and hidapi 0.15.0 on
  Windows) instead of copies from 2013. Building needs them, see README.md.
- Linux: the hints logged when the G19 or a HID device is not accessible
  point to the LCDHost udev rules instead of suggesting a world-writable
  device.
- Links in plugin settings can be clicked, and long texts wrap.
- G19: LCDHost no longer refuses to look for the G19 while Logitech Gaming
  Software runs; the status tells when the display is not available.

### Fixed

- The HID layer was restarted every two seconds when no HID device was
  connected.

### Removed

- The linker's `.lib` and `.exp` files from the Windows build.

## [0.1.0] - 2026-09-27

### Changed

- LCDHost now requires Qt 6 (6.8 or later). Qt 4 and Qt 5 code paths are gone.
- Timers use `QElapsedTimer` and regular expressions use
  `QRegularExpression`.

- Weather: data now comes from Open-Meteo (free, no API key) instead of the
  defunct Yahoo! Weather API. Locations are looked up by name ("Paris,
  France") or given as "latitude, longitude". Existing layouts and image
  maps keep working: conditions are still reported with the former Yahoo!
  weather codes.

### Added

- Hardware setup guide (docs/HARDWARE.md) and udev rules for Linux
  (packaging/linux/70-lcdhost.rules).

### Fixed

- Weather and DataViewer image maps and DataViewer data files failed to
  load when they used LF line endings, which is the case of the bundled
  layouts since 0.0.41.
- Cursor plugin: adding a secondary cursor after "Secondary Cursor [n]"
  always produced "[2]".
- LCoreReboot: possible read past the end of the process path when
  translating device paths to drive letters.
- Monitoring (Core Temp): the CPU name is read within the bounds of the
  shared-memory field.

### Removed

- The bundled Qt model test and an unused qmake include file.

## [0.0.42] - 2026-09-27

### Changed

- The repository moved to [LokLakh-s/LCDHost-Revival](https://github.com/LokLakh-s/LCDHost-Revival);
  links in the application and documentation point to it.

## [0.0.41] - 2026-09-27

### Removed

- The automatic update mechanism. It downloaded plugins and installers over
  plain HTTP without verifying them, and its server no longer exists.
- Monitoring sources for discontinued software: Fraps, classic RivaTuner (and
  the RivaTuner shared memory writer), ATITrayTools, HWMonitor and Logitech
  battery Sidebar gadgets, and the EVEREST fallback of the AIDA64 source.
- Online lyrics lookup in Now Playing (LyricWiki, LyrDB and Letras are gone).
  The `{lyrics}` token is kept but stays empty.
- Unused sources, build outputs and obsolete scripts.

### Changed

- The About and Welcome dialogs point to the GitHub repository instead of
  the defunct forum.
- Line endings are normalized to LF.

### Added

- Contributor documentation, code of conduct, security policy, issue and
  pull request templates, roadmap and architecture overview.

## [0.0.40] - 2026-09-27

### Fixed

- Windows builds with current MSVC and Windows SDK (Qt 4 API leftovers,
  struct packing around Windows headers, missing `user32` link).
- The fallback to the default layout directory looked for the wrong path.

### Added

- Bundled layouts are installed on first run.
- Windows CI build with the Qt runtime and layouts included, and a startup test.

## [0.0.39] - 2026-09-27

### Fixed

- Crash at startup and when the class or instance selection is cleared.
- Linux: plugins now load regardless of the working directory.

### Added

- Plugin load failures are logged.
- Build instructions, headless smoke test and Linux CI.

[Unreleased]: https://github.com/LokLakh-s/LCDHost-Revival/compare/v0.5.0...HEAD
[0.5.0]: https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.5.0
[0.4.0]: https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.4.0
[0.3.0]: https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.3.0
[0.2.0]: https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.2.0
[0.1.0]: https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.1.0
[0.0.42]: https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.0.42
[0.0.41]: https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.0.41
[0.0.40]: https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.0.40
[0.0.39]: https://github.com/LokLakh-s/LCDHost-Revival/releases/tag/v0.0.39
