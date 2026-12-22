## [Pixel Reader](https://github.com/ealang/pixel-reader)

An ebook reader app for the Miyoo Mini. Supports epub and txt formats.

![Screenshot](resources/demo.gif) <img width="184" height="244" alt="20261216_105543" src="https://github.com/user-attachments/assets/309d0f1f-4ce6-4b3b-8a64-e6203d02a885" />


## Fork changes

This is a personal fork with a CPU/battery pass and several new features on
top of upstream, all reachable from the in-app Settings menu (press X) unless
noted otherwise:

- **Lower idle CPU/battery use**: the main loop now sleeps on real input
  events instead of polling at a fixed 20Hz forever, so the device should stay
  cooler and last longer with a book open and idle.
- **Screen rotation**: 0/90/180/270 degrees, takes effect immediately.
- **Custom colors**: a 5th "Custom" theme with user-editable background and
  foreground colors (6 rows to step each RGB channel).
- **Battery %**: shown top-right as a battery-shaped icon (with a thin
  charge gauge) when running on Miyoo Mini/Mini+ hardware under Onion OS.
- **Reading margin**: a small fixed left/right margin so text no longer runs
  flush to the screen edge.
- **Dyslexia-friendly font**: OpenDyslexic is bundled alongside the default
  fonts, selectable from the Font row like any other.
- **Folder styling**: folders in the book list render with a trailing `/`
  and in a secondary color so they stand out from files.
- **Per-book read %**: files you've started show how far you got, without
  needing to reopen them.
- **Gallery/cover view**: a grid view with epub cover thumbnails, alongside
  the original list view - toggle with the "Browse view" setting (takes
  effect the next time you launch the app).
- **Auto-scroll**: press Y while reading to start a smooth, pixel-by-pixel
  auto-scroll; hold L2/R2 to adjust its speed; any D-pad press or Y again
  stops it.
- **Bookmarks**: press START while reading to mark or unmark the current
  page (shown with a ★ before the chapter title in the title bar). Press
  SELECT to jump to a bookmark or table of contents entry from one combined
  list.

**New in V1.1:** : the app opens on a gallery view of latest opened books so it's easier to share the device with other people. This gallery is limited to the 12 latest books.

**New in V1.2:** the buttons are set in `keymap.cfg` (action on the left, buttons on the right). L1/R1 turn pages by default, and L2/R2 adjust the auto-scroll speed.

**New in V1.3:** word lookup. When auto-scroll is off, press the speed-up or
speed-down button to select a word: move with the D-pad, press A to look it up,
B to cancel. The definition opens in a scrollable view. The dictionary is chosen
in the Settings menu, under "Dictionary". See [Dictionaries](#dictionaries).

## Dictionaries

Dictionaries are not part of the app zip. They are optional downloads, one zip
per language, each with its own licence notice:

- `pixel_reader_dictionary_en.zip`: English, from WordNet 3.1 (definitions only).
- `pixel_reader_dictionary_fr.zip`: French, from the Littré (XMLittré, first 300 characters of each entry).

**Installing one:**

1. Unzip it on your computer. The zip holds a `dictionaries` folder.
2. Copy that `dictionaries` folder into the app folder on the SD card:
   - Onion: `App/PixelReader/dictionaries/`
   - MiniUI: `Tools/PixelReader.pak/dictionaries/`
   - Do not put it in the root of the SD card.
3. Open the Settings menu and select **Dictionary**. Each press cycles through
   the dictionaries that are actually installed. The default is `en`.

If no dictionary is installed, the row shows "none installed" and lookups show
a message explaining where to copy the file.

**Adding a language that is not included:**

A dictionary is a plain text file named `<name>.dict` in the `dictionaries`
folder. Each line holds one headword and its definition, separated by a tab:

```
headword<TAB>definition
```

- Encode in UTF-8, with `\n` line endings. Headwords are lowercase, and a
  definition must not contain a tab or a newline.
- Sort the lines by bytes: `LC_ALL=C sort`. The app searches the file by binary
  search, so an unsorted file gives wrong results.
- The file name without `.dict` is the name shown in the Settings menu.

To build one from an existing source:

- **StarDict** dictionaries (`.idx`/`.dict`, the dictionary file can be
  compressed with `dictzip`): decompress the `.dict` file, then run
  `tools/stardict_to_dict.cpp`:
  `./stardict_to_dict file.idx file.dict out.dict 300`
  The output is already sorted and in the right format.
- **WordNet** databases: `tools/wordnet_to_dict.cpp` (see its header comment).
- **Other sources**: write a small converter that emits the format above, then
  sort it. Check the source's licence before distributing the result, and
  include its notice next to the file.

To check a new dictionary, `tools/dictionary_lookup_test.cpp` verifies that
every headword in the file can be found.

## Miyoo Mini Installation

Supports Onion, MiniUI, and the default/factory OS.

1. [Download the latest release](https://github.com/ealang/pixel-reader/releases). Make sure to get the correct zip file for your OS. For Onion or default/factory OS: `pixel_reader_onion_xxx.zip`. For MiniUI: `pixel_reader_miniui_xxx.zip`. 
2. Extract the zip into the root of your SD card.
3. Boot your device, and the app should now show up in the apps/tools list.

The default location for book files is `Media/Books`.

## Development Reference

### Desktop Build

Install dependencies (Ubuntu):
```
apt install make g++ libxml2-dev libzip-dev libsdl1.2-dev libsdl-ttf2.0-dev libsdl-image1.2-dev
```

Build:
```
make -j
```

Find app in `build/reader`.

### Miyoo Mini Cross-Compile

Cross-compile env is provided by [shauninman/union-miyoomini-toolchain](https://github.com/shauninman/union-miyoomini-toolchain). Docker is required.

Fetch git submodules:
```
git submodule init && git submodule update
```

Start shell:
```
make miyoo-mini-shell
```

Create app packages:
```
./cross-compile/miyoo-mini/create_packages.sh <version num>
```

### Run Tests

[Install gtest](https://github.com/google/googletest/blob/main/googletest/README.md).

```
make test
```
