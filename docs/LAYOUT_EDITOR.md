# Layout editor guide

A **layout** is what LCDHost shows on the LCD: a tree of **elements** (texts,
images, dials, graphs...), each with a position, a size and its own settings.
Layouts are XML files, by default in `Documents/LCDHost/layouts/`. This guide
covers the **Layout** tab of the main window; the elements themselves come
from plugins, described in the [plugin reference](PLUGINS.md).

## Before you start

1. In the **Plugins** tab, load the plugins whose elements you want to use
   (select a plugin, then **Load**). An element of a plugin that is not loaded
   stays in the layout with its settings, but shows nothing.
2. In the **Output** tab, pick the device to draw on. Without a Logitech
   keyboard, a *Virtual* device of the VirtualLCD plugin shows the LCD in a
   window.

The layout is drawn at the resolution of the output device (320x240 for the
G19, 160x43 for the G13, G15, G510 and Z-10).

## The Layout tab

- **Preview**: the layout as the LCD shows it. **Zoom** enlarges it for
  precise work.
- **Classes**: every kind of element offered by the loaded plugins, sorted
  in folders (*Static*, *System/CPU*, *3rdParty/Music*...).
- **Instances**: the elements of the layout, as a tree. An element can hold
  other elements: its children move with it, and the order of the list is the
  drawing order (later elements are drawn on top).
- The settings of the selected element, on the right: **General**,
  **Position and Size**, then the settings of its plugin.

## Adding, moving and removing elements

- **Add**: drag a class from **Classes** onto the preview, where the element
  should go. Drop it on an element of the **Instances** tree instead to make
  it a child of that element.
- **Copy**: drag an element from the **Instances** tree onto the preview.
- **Move**: drag the element in the preview, or select it and use the arrow
  keys (one pixel per press). Its offsets follow (see below).
- **Group**: drag an element onto another one in the **Instances** tree, or
  pick its **Parent** in the General settings.
- **Remove**: select it, in the preview or the tree, and press **Delete**.
- Double-click an element in the preview to jump to its settings.

## General settings

- **Name**: the name shown in the tree, and in the lists of other elements
  (for alignment and data links). Give useful names in larger layouts.
- **Parent**: the element this one belongs to (the layout itself, or another
  element).
- **Class**: the kind of element. Changing it keeps the position and the
  settings that the new class also has.
- **Coords**: the position and size in pixels, for information.
- **Layer**: the drawing order among the elements of the same parent; higher
  is drawn on top.
- **Alerts**: saved with the layout for plugin alerts, which no plugin uses
  yet.

## Position and size

Positions are relative, so a layout keeps its shape when an element grows or
moves. Each axis is set the same way; here for **X** (horizontal), **Y** is
the same with *top* and *bottom*:

- **Align**: which point of this element is placed: its *left* edge, its
  *center* or its *right* edge.
- **With**: the element it is placed against: the parent, or another element
  of the same parent.
- **Side**: which point of that element: *left*, *center* or *right*.
- **Offset**: the distance in pixels from that point.

For example, to center a text on the LCD: Align *center*, With the layout,
Side *center*, Offset 0. To put a text right after an image: Align *left*,
With the image, Side *right*, Offset 2. If the image grows, the text follows.

**Width** and **Height** each have:

- **Source**: what the size is based on: `<Plugin>` (the size the element
  asks for, such as the length of a text), the parent, or another element of
  the same parent.
- **Method** and **Modifier**:
  - *adjust*: the size of the source, plus the modifier in pixels (0 = the
    same size).
  - *permille*: the modifier in thousandths of the size of the source (500 =
    half).
  - *left* / *top*: up to the left (or top) edge of the source, plus the
    modifier.
  - *right* / *bottom*: up to the right (or bottom) edge of the source, plus
    the modifier: for example a bar that ends 4 pixels before the right edge
    of the LCD.
  - *absolute*: the modifier in pixels, whatever the source.

Sizes are limited to 800 pixels.

## Element settings and data links

Below the position, each element has the settings of its plugin: text,
font, colors, images, the data to show... Files (images, texts) are stored
relative to the folder of the layout, so keep them next to it when you share
a layout.

The button at the left of a setting links it to data, so one element can
follow another:

- **Read data from another item**: the setting takes its value from a
  setting of another element, or from data a plugin publishes (for example
  the keys of a Logitech keyboard, or a value of the Monitoring plugin). The
  setting then changes on its own, and its own field is ignored.
- **Name**: an optional alias under which this setting is offered to other
  elements.

Most settings are offered to the others as `<element name>/<setting name>`:
for example, link the color settings of several elements to the color of one
of them, and changing that one recolors them all. Plugins also publish their
own data this way, such as the keys of the Logitech keyboards, which the
Cursor elements read.

## Saving and opening

- **File > Save** (Ctrl+S) and **Save As...** write the layout as XML. The
  title bar shows `*` while there are unsaved changes.
- **File > New** (Ctrl+N) starts an empty layout, **File > Open...** (Ctrl+O)
  opens another one, and **File > Reload** (Ctrl+R) reloads the current one
  from its file. LCDHost reopens the last layout at the next start. A layout can also be given on the command line:
  `LCDHost path/to/layout.xml` (add `--hidden` to start in the notification
  area).
- **Tools > Screenshot** (Ctrl+P) saves the current LCD image as
  `screenshot-NN.png` in the folder of the layout.
- **Tools > Clean layout** removes the settings that no plugin uses any more
  (left over from older versions of a plugin). Load every plugin the layout
  uses first: the settings of an element whose plugin is not loaded count as
  unused.

## Tips

- Start from a bundled layout and change it: **File > Open...** in
  `Documents/LCDHost/layouts/`.
- Group the elements of a panel under one parent (for example a
  *Rounded rectangle* of the Decor plugin): moving the parent moves the panel.
- Prefer relative positions (With another element) to fixed offsets from the
  layout: texts change length with their values and the language.
