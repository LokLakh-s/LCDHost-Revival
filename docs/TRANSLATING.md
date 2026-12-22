# Translating LCDHost

LCDHost shows its interface in the language of the system when it has a
translation for it, and in English otherwise. It ships with French, German and
Spanish. Qt's own texts (standard buttons and dialogs) come from Qt's
translations, which the Windows build and the AppImage bundle.

The French, German and Spanish translations were written by AI and have not
yet been reviewed by native speakers: corrections are welcome.

## What is translated

- The LCDHost application: main window, dialogs, menus and messages. Its
  texts are in `applications/LCDHost/translations/lcdhost_<lang>.ts`, one file
  per language, in the Qt Linguist format.
- Not the plugins: their setting names and texts are not translated, and
  layouts store settings under those English names.
- Not the log messages, which stay in English for bug reports.

## Fixing or completing a translation

Open the `.ts` file in [Qt Linguist](https://doc.qt.io/qt-6/linguist-translators.html)
(part of the Qt tools), or in any text editor: each text is a `<message>`,
with the English `<source>` and its `<translation>`.

- Keep the placeholders `%1`, `%2`, `%n`, the HTML tags (`<br>`, `<a ...>`),
  the line breaks and the `&` that marks a menu shortcut (`&File`).
- `%n` texts have one form per plural form of the language
  (`<numerusform>`).
- An unfinished translation (`type="unfinished"`) is not shown: LCDHost
  falls back to English for that text.

The build compiles the `.ts` files into the executable; there is nothing to
copy. To test another language than the system's, start LCDHost with another
locale on Linux (`LC_ALL=de_DE.UTF-8 ./LCDHost`), or change the display
language of Windows.

## Adding a language

1. Add `translations/lcdhost_<lang>.ts` to the `TS_FILES` of
   `qt_add_translations` in `applications/LCDHost/CMakeLists.txt`, where
   `<lang>` is the language code (`it`, `pt_BR`).
2. Run the update below: it creates the file with every text to translate.
3. Translate, and add the language to the `--translations` list of
   `windeployqt` in `.github/workflows/build.yml`, for Qt's own texts.

## After changing texts in the code

Texts in the code go through `tr()` (or `QObject::tr()`), and texts in `.ui`
files are translatable unless marked `notr="true"` (placeholders such as
`TextLabel`, numbers, shortcuts). After adding or changing such texts, refresh
the `.ts` files from a configured build folder:

```sh
cmake --build build --target update_translations
```

It reads every source file of `applications/LCDHost`, those of the other
operating systems included, adds the new texts as unfinished, and removes the
texts that no longer exist. Commit the `.ts` files with the change.
