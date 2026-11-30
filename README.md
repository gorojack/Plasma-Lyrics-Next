# Plasma Lyrics Next

A KDE Plasma 6 Panel widget (Plasmoid) that displays synchronized media lyrics, translations, album art, track info, and playback controls via MPRIS2 D-Bus.

## Features

- **MPRIS2 Integration**: Automatically follows the active/most recently played media player, with player blacklist filtering and manual player switching.
- **Multi-Source Lyrics**:
  - Local `.lrc` / `.trans.lrc` files (`local`)
  - LRCLIB (`lrclib`)
  - NetEase Cloud Music (`netease`, including word-by-word `yrc` and translations)
  - QQ Music (`qqmusic`, including translations)
- **Word-by-Word Karaoke & Sync**: Supports enhanced LRC (`<mm:ss.xx>`) and NetEase `yrc` word timing, plus configurable global latency compensation and per-track offset adjustment.
- **Modular Panel UI**: Toggleable album art (rounded square or spinning circular vinyl), track title/artist, hover/inline playback controls, single-line inline bilingual or stacked two-line lyrics, duration, and progress bar.
- **Bilingual UI**: Automatic Chinese / English UI following system locale, with manual override.

## Build & Install (User Directory `~/.local`)

### Dependencies

- CMake >= 3.20
- Qt 6 >= 6.5 (`Core`, `DBus`, `Network`, `Qml`, `Quick`, `Test`)
- KDE Plasma 6 runtime (`Kirigami`, `Plasma`, `KCMUtils`)

### Commands

```bash
cmake -B build -DBUILD_TESTING=ON
cmake --build build -j4
ctest --test-dir build --output-on-failure
cmake --install build
systemctl --user restart plasma-plasmashell
```
