# Plugin reference

LCDHost does little on its own: plugins provide the **elements** you place in
layouts (see the [layout editor guide](LAYOUT_EDITOR.md)) and the **drivers**
of the LCDs. Plugins are off until you load them in the **Plugins** tab;
selecting a plugin there shows its description and, for some, its own
settings (shared by all layouts).

Element names below are as they appear in the **Classes** list, with their
folder. Each element also has its own settings in the editor (texts, fonts,
colors, images, which value to show...), with help on most of them.

Plugins marked *Windows* are only built for Windows.

## Output drivers

| Plugin | What it does |
|---|---|
| **Lg320x240** | Drives the 320x240 color LCD of the Logitech G19 and G19s directly over USB, and reports their G-keys, M-keys and LCD keys to layouts. On Windows, its settings install the WinUSB driver the display needs; on Linux, the udev rules. |
| **Lg160x43** | Drives the 160x43 LCD of the Logitech G13, G15, G15 v2, G510 and Z-10 over HID, and reports their keys. No driver needed; on Linux, its settings install the udev rules. |
| **Backlight** (LgBacklight) | Sets the keyboard backlight: a color on the G13, G19 and G510, off, dim or bright on the G11 and G15. A layout can set it through a data link named `/plugin/backlight/all/set` on any color setting. |
| **Network Display** (NetworkDisplay) | A display of the size you choose, shown on a web page of your local network: on a phone, a tablet, a Raspberry Pi, any device with a web browser. Off until you tick **Show the network display** in its settings, which then give the addresses to open and an access code that every request needs (**New access code** shuts out the devices that had the old one). Other programs, such as an ESP32 with a small screen, can read `/frame.png`, `/frame.jpg` or the MJPEG stream `/stream.mjpg` with the same `?code=`. The connection is plain HTTP: use it on a network you trust. |
| **USB Display** (UsbDisplay) | Drives the small USB screens sold for PC cases that use the "revision A" protocol: the Turing Smart Screen 3.5" and the UsbMonitor 3.5", 5" and 7". Its settings set the orientation (landscape by default) and the brightness. Not yet tried on a real screen. On Linux, your account needs access to the serial port (see [HARDWARE.md](HARDWARE.md)). |
| **Virtual LCD** (VirtualLCD) | Two LCDs shown in windows, a 320x240 color one and a 160x43 monochrome one, to build layouts without the hardware. |
| **LgLcdMan** | *Windows.* Draws through the Logitech Gaming Software instead of directly. Not in the releases: it needs the proprietary Logitech LCD SDK to build. |

See [HARDWARE.md](HARDWARE.md) for the setup of each device.

## Basic elements

| Plugin | Elements | Notes |
|---|---|---|
| **Text** | *Static*: Text, Text (file). *System/Date and time*: Date (Text), Time (Text). *System/CPU*: Average Load (Text). *System/Memory*: physical and virtual memory available, total and used (Text). *System/Network*: Inbound and Outbound Bandwidth Usage (Text), Network Data Received and Sent (Text). | Fonts, colors, alignment, scrolling of long texts; dates and times use a format of your choice. |
| **Image** | *Static*: Image, Static Image 2. | Shows an image file (PNG, JPEG...). *Image* is written in C, as an example of a plugin in C. |
| **Decor** | *Static*: Background, Rounded rectangle. | Plain or gradient fills and frames, useful as panels to group elements. |
| **Bar** | *System/CPU*: Average Load, Core Load. *System/Memory*: physical and virtual memory used. *System/Network*: Inbound and Outbound Bandwidth Usage. All "(Bar)". | Plain colors or images; Core Load shows one bar per core. |
| **Dial** | The same values as **Bar**, as dials and pies (Average Load, Core Load, Memory used), plus *System/Date and time*: Time (Dial), an analog clock. | Needles and faces can be drawn or taken from images. |
| **Graph** | The same values as **Bar**, as graphs over time. | From 5 seconds to 2 hours of history (up to 600 samples). |
| **ColorSwatch** | *Static*: Color Swatch, and the same system values as **Bar**. | A color that moves between two colors with a value: for example green at 0% load, red at 100%. |

The system values (CPU, memory, network) come from LCDHost itself; their
refresh rates are set in the **System** tab.

## Layout logic

| Plugin | Elements | Notes |
|---|---|---|
| **Cursor** | *Cursor*: Cursor Controller, Cursor Rectangle, Cursor Image, Cursor Page, Cursor Action, Quick Action. | Menus, pages and tabs driven by keys of the keyboard. The Cursor Controller holds a cursor position on a grid and moves it with the keys you pick; the other elements react to it: rectangles and images change when the cursor is on them or selects them, a page shows only when the cursor is on its coordinate (new pages are at 1,1), and a Cursor Action runs a list of actions when selected (open another layout, move the cursor, open a web page, or run a program: a layout can only run a program after you allow it in the settings of that Cursor Action). Quick Action opens another layout on a key, or after a delay. |
| **Logic** | *Miscellaneous/Logic*: Logic Box, Ticker. | A Logic Box reads two linked values and turns them into an output through rules (chain boxes for more inputs): the bundled Eos layout uses them to show the TeamSpeak or music panel when those programs run. A Ticker counts at a set rate, to drive animations through data links. |

## Data from other programs

| Plugin | Elements | Notes |
|---|---|---|
| **Monitoring** | *3rdParty/System Monitoring*: Monitoring (Text), (Bar), (Dial), (Graph), (Image), (ColorSwatch). | *Windows.* Temperatures, fan speeds, voltages, loads... read from AIDA64, MSI Afterburner, CoreTemp, GPU-Z, HWiNFO (5 and later: enable **Shared Memory Support** in HWiNFO) or SpeedFan, whichever runs. Each element picks the program, then the sensor. |
| **Drive Stats** (DriveStats) | *System/Drives*: Drive Performance (Text), (Bar), (Dial), (Graph), (Image), (ColorSwatch). | *Windows.* Reads and writes per second, free space and the like, per drive. Same elements as Monitoring. |
| **Now Playing** | *3rdParty/Music*: Now Playing (Text), (Album Art), (Progress Bar), (Status Image), Remote Control, and on Windows Now Playing Emulator (Text). | The track playing, with album art and progress. On Linux: any player that supports MPRIS, as the media controls of the desktop do (Spotify, VLC, Rhythmbox, Elisa, web browsers...). On macOS: no player yet. On Windows: iTunes, Winamp, foobar2000 (with its API plugin), VLC (2.1 and later: enter the password of its web interface in the plugin settings), Spotify, or any player that reports to Windows (*System*), and older players that announce their track to Windows Live Messenger (*MSN interface*: artist, album and title only; turn it off in the plugin settings if another program needs these messages). Remote Control maps keys of the keyboard to play and pause, stop, next and previous track, shuffle, repeat, and opening or closing the player; a layout only starts a player program after you allow it in the settings of the Remote Control. Now Playing Emulator (Text) takes the player and track from its own settings, to design a layout without a player. |
| **TS3** | *3rdParty/TeamSpeak 3*: nickname, channel name and who is speaking (Text); connection, mute, speaking and combined status (Image). | TeamSpeak 5 and 6: the first time, TeamSpeak asks you to allow LCDHost (if you refused, click **Ask TeamSpeak again** in the settings of this plugin). TeamSpeak 3: with its ClientQuery plugin; from TeamSpeak 3.1.3, enter its API key in **API Key** in the settings of this plugin (TeamSpeak: Tools > Options > Addons > ClientQuery > Settings). The elements keep the *TeamSpeak 3* name for every version. |
| **DataViewer** | *Dynamic/DataViewer*: Data Text, Data Bar, Data Dial, Data Image, Data Expired Image, Data Connector. | Shows data that a game or another program writes to a file (or, on Windows, keeps in its memory), described by a data map file. |
| **Mailcount** | *System/Mail*: Unread mail (Icon), Unread mail (Text). | *Windows in practice*: the number of unread e-mails that a mail client such as Thunderbird reports to Windows. |

## Internet

| Plugin | Elements | Notes |
|---|---|---|
| **Weather** | *Weather*: Weather Text, Weather Image, Weather Browser Opener. | Current weather and a five-day forecast from [Open-Meteo](https://open-meteo.com/) (no account needed). Enter the location (a city, optionally with region or country, or "latitude, longitude") and the units in the plugin settings, shared by all layouts. Weather Image picks images through an image map file; the opener shows the forecast in a web browser. |
| **WebKit** | *Dynamic*: WebKit URL, WebKit HTML, WebKit local file, RSS feed (Text), RSS feed (Body). | Web pages, your own HTML (with JavaScript) and RSS feeds, rendered by the bundled WebKitServer program (Qt WebEngine). |

## Other plugins

| Plugin | What it does |
|---|---|
| **LCoreReboot** | *Windows.* Restarts a frozen Logitech Gaming Software (`LCore.exe`) in the notification area. Only useful with the LgLcdMan driver. |

A few elements in the *Test* folder (Test Dial, Aida64 DataWriter) exist to
test the plugins and are not meant for layouts.

## Plugins and layouts

- Plugin settings, such as the TeamSpeak API key or the weather location,
  stay on your computer: they are not saved in layouts.
- A layout that uses an element of a plugin that is not loaded keeps it and
  its settings; load the plugin to see it.
- Plugins that crash are stopped without taking LCDHost down; the **Plugins**
  tab counts their crashes.
