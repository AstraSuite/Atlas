<p align="center">
  <img src="assets/atlas.svg" width="140" alt="Atlas Logo">
</p>

<h1 align="center">Atlas</h1>

Atlas is a fast, lightweight Material Design 3 file manager built with C++, Qt 6, KDE Frameworks 6 and QML.

It needs no desktop shell: Caelestia Shell, Quickshell and Plasma are not required.

## Dependencies

### Build Dependencies (Required)

- CMake 3.21+ and a C++20 compiler (GCC or Clang)
- Qt 6.10+ development packages: Core, Gui, Widgets, Qml, Quick, QuickControls2, Concurrent,
  Network, Multimedia and ShaderTools
- KDE Frameworks 6 development packages: KIO, Solid, Bookmarks, FileMetaData, CoreAddons and
  Service

On Arch Linux:

```bash
sudo pacman -S --needed cmake qt6-base qt6-declarative qt6-multimedia qt6-shadertools qt6-svg \
    kio solid kbookmarks kfilemetadata kcoreaddons kservice
```

### Runtime Dependencies (Required)

- Qt 6 runtime libraries: `qt6-base`, `qt6-declarative`, `qt6-svg` and `qt6-multimedia`
- KDE Frameworks 6 runtime libraries: `kio`, `solid`, `kbookmarks`, `kfilemetadata`,
  `kcoreaddons` and `kservice`

### Optional Dependencies

- `qt6-webengine` (for QtPdf): viewing PDFs inside Atlas; without it they open in their own app
- `qmltermwidget`: the terminal panel under the files (F4); without it F4 opens your terminal app
- `kio-extras`: SFTP, SMB and other network locations, phones over MTP, more thumbnail types,
  and browsing archives inside Atlas
- `udisks2`: mounting and ejecting external drives
- `xdg-utils`: default application launching via `xdg-open`
- `git`: inline repository status, branch tracking, and Git modal operations
- `ffmpeg`: media tools for video and audio (trim/clip, format conversion, rotate/flip), and `ffprobe` for audio and video details in the preview panel and properties dialog
- `imagemagick`: image conversion in the Media Tools menu (supports any readable format, including SVG, PDF, HEIC)
- `exiv2`: editing the EXIF comment of a photo in the properties dialog (reading EXIF needs nothing extra)
- [KiiteShell](https://github.com/Kiite-Org/KiiteShell): its wallpaper palette, and its TTY theme, which Atlas follows by default (Preferences → General → Style)
- `caelestia-cli`: dynamic color palette and accent syncing with Caelestia, used when KiiteShell isn't
- `papirus-icon-theme` and `papirus-folders`: optional live folder colours, used only when Papirus is your icon theme (Atlas otherwise follows whatever icon theme you use)
- Archive tools: `p7zip`, `tar`, `gzip`, `bzip2`, `xz`, `zip`, `unzip` for archive extraction and compression

## Build Instructions

The QML, fonts and assets are compiled into a single `atlas` binary.

```bash
# Build
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Run file manager locally
./build/atlas
```

## Installation

```bash
# Install the binary, its desktop entry and its icon
sudo cmake --install build

# Or install to a custom prefix
cmake -B build -DCMAKE_INSTALL_PREFIX=~/.local
cmake --build build
cmake --install build
```

### Uninstallation

CMake records what it installed:

```bash
xargs -d '\n' sudo rm -v < build/install_manifest.txt
```

Arch Linux users can install the `astra-atlas`, `astra-atlas-git` or `astra-atlas-bin` package
from the AUR instead (see [packaging/](packaging/README.md)).

## Documentation

Documentation for working on Atlas is in [docs/](docs/README.md).

## Credits and Licensing

This project is licensed under the GNU General Public License v3.0 (GPLv3).

Atlas incorporates design tokens, QML components, animations, styling and C++ components (blobs, ButtonRow, AnimatedRepeater, the lazy views) derived from [Caelestia Shell](https://github.com/caelestia-dots/shell), copied into the source tree so Atlas runs without it. Heavy credit and gratitude go to the authors and contributors of Caelestia Shell for their work under the GPLv3 license.

Atlas also bundles soramanew's [M3Shapes](https://github.com/soramanew/m3shapes) under the Apache License 2.0. [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) lists every third-party file and its licence.

