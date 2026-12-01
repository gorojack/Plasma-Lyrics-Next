# Plasma Lyrics Next

A KDE Plasma 6 Panel widget (Plasmoid) that displays synchronized & word-by-word media lyrics, translations, album art, track info, and playback controls via MPRIS2 D-Bus.

## Screenshots

### Panel View
![Panel View](docs/assets/pannel_01.png)

### Desktop Widget View (Adaptive Sizes)
![Desktop Widget View](docs/assets/widget_01.png)

### Full Lyrics Popup
| Synced Lyrics | Controls & Switcher |
| :---: | :---: |
| ![Popup 1](docs/assets/popup_01.png) | ![Popup 2](docs/assets/popup_02.png) |

### Settings
![Settings](docs/assets/settings_01.png)

## Features

- **MPRIS2 Integration**: Automatically follows the active/most recently played media player, with player blacklist filtering and manual player switching.
- **Multi-Source Lyrics**:
  - Local `.lrc` / `.trans.lrc` files (`local`)
  - LRCLIB (`lrclib`)
  - NetEase Cloud Music (`netease`, including word-by-word `yrc` and translations)
  - QQ Music (`qqmusic`, including translations)
- **Word-by-Word Karaoke & Sync**: Supports enhanced LRC (`<mm:ss.xx>`) and NetEase `yrc` word timing, plus configurable global latency compensation and per-track offset adjustment.
- **Modular Panel UI**: Toggleable album art (rounded square or spinning circular vinyl), track title/artist, hover/inline playback controls, single-line inline bilingual or stacked two-line lyrics, duration, and progress bar.
- **Auto-Hide**: Automatically hides lyrics when unavailable and hides the entire widget when no media is playing.
- **Bilingual UI**: Automatic Chinese / English UI following system locale, with manual override.

## Installation

### Option 1: Install Pre-built `.plasmoid` using `kpackagetool6`

> **Note**: The pre-built package in [Releases](https://github.com/gorojack/Plasma-Lyrics-Next/releases) targets `linux-x86_64` and is built against Arch Linux (Qt 6). If your distribution ships an older Qt 6 version and fails to load the plugin, please build from source (Option 2).

1. Download `com.github.gorojack.lyricsnext-linux-x86_64.plasmoid` from the [Releases](https://github.com/gorojack/Plasma-Lyrics-Next/releases) page.
2. Install (or upgrade) the Plasmoid:

```bash
# First-time install
kpackagetool6 -t Plasma/Applet -i com.github.gorojack.lyricsnext-linux-x86_64.plasmoid

# Or upgrade an existing installation
kpackagetool6 -t Plasma/Applet -u com.github.gorojack.lyricsnext-linux-x86_64.plasmoid

# Restart Plasma Shell to load the widget
systemctl --user restart plasma-plasmashell
```

To uninstall:

```bash
kpackagetool6 -t Plasma/Applet -r com.github.gorojack.lyricsnext
```

### Option 2: Build & Install from Source (User Directory `~/.local`)

#### Dependencies

- CMake >= 3.20
- Qt 6 >= 6.5 (`Core`, `DBus`, `Network`, `Qml`, `Quick`, `Test`)
- KDE Plasma 6 runtime (`Kirigami`, `Plasma`, `KCMUtils`)

#### Commands

```bash
cmake -B build -DBUILD_TESTING=ON
cmake --build build -j4
ctest --test-dir build --output-on-failure
cmake --install build
systemctl --user restart plasma-plasmashell
```
