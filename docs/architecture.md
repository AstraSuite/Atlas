# Architecture

Atlas is one binary, `atlas`, written in C++ on Qt 6 and KDE Frameworks 6. C++ owns the
filesystem, processes, settings and system integration; QML owns every pixel. This page
describes how the two halves meet.

Atlas depends on no desktop shell. The pieces of [Caelestia Shell](https://github.com/caelestia-dots/shell)
it builds on are copied into `src/vendor/caelestia` and `qml/components`, with their
provenance noted at the top of each file and in `THIRD_PARTY_NOTICES.md`.

## Layout

| Path | Contents |
|------|----------|
| `src/main.cpp` | Application and engine setup. |
| `src/app/` | `AppController` (preferences and remembered UI state), `TabManager`, `ShortcutManager` and the command line (`cli.cpp`). |
| `src/models/` | `FileSystemModel` and its `FileSystemEntry` rows, `PlacesModel`, `DriveManager` and `FileMetadata`. |
| `src/services/` | The services QML calls: file operations, opening and running files, MIME defaults, network locations, git, media tools, uploads, and `PromptService`, which asks KIO's questions in QML. |
| `src/theme/` | `Colours`, `Tokens` and the font builders, the Material Symbols catalogue and `PapirusWatcher`. See [Theming](theming.md). |
| `src/providers/` | The `image://icon` and `image://thumb` image providers. |
| `src/util/` | Paths and XDG dirs, process launching, settings, formatting, recent files, icon lookup (`icons.cpp`), and `qthelpers.cpp` for application setup. |
| `src/vendor/caelestia/` | caelestia-shell's C++ components, vendored: the blob frame (`BlobGroup`, `BlobRect`, `BlobInvertedRect`), `ButtonRow`, `AnimatedRepeater`, `LazyGridView`, `LazyListView`, `FilterModel` and the pure helpers of `CUtils`. |
| `third_party/m3shapes/` | soramanew's M3Shapes (Apache-2.0), built as the static `AtlasShapes` QML plugin. |
| `qml/Main.qml` | The window, the blob frame, the tab/split container, the footer search, every modal, and the global shortcuts. |
| `qml/components/` | The component library and the feature UI, grouped by folder (`views`, `navigation`, `tabs`, `search`, `statusbar`, `dialogs`, `menus`, `panels`, `media`, `settings`, `controls`, `containers`). |
| `assets/` | Fonts, the icon, the desktop entry and the Material Symbols name list. |
| `CMakeLists.txt` | Globs every source, QML file and asset into the `atlas` QML module at `qrc:/qt/qml/atlas/...`. Header basenames must be unique, because qmltyperegistrar includes headers by file name. |

## Startup

`main.cpp` parses the command line, sets a 32-bit RGBA surface format (to avoid RGB565
banding), and creates a `QApplication`: KIO's widget-side jobs need one, though no widget is
ever shown. It then copies settings from the old `prism` organisation on first run,
registers the bundled fonts, installs Atlas's prompts as KIO's job UI, adds the image
providers and loads `Main` from the `atlas` QML module via `loadFromModule`.

| Option | Effect |
|--------|--------|
| `[path]` | Open this folder, or the folder containing this file. `file://` URLs work. |
| `-d`, `--directory <dir>` | Same, as an option. |
| `--hidden` | Show hidden files, and remember it. |
| `--light`, `--dark` | Force a palette instead of following KiiteShell's or Caelestia's scheme. |
| `--tty` | Use the TTY look for this run. See [Theming](theming.md#tty). |

The options are kept in `cli::options()`. Services read them as the QML engine creates
them: `TabManager` opens the given folder in its current tab, `AppController` applies
`--hidden`, and `Colours` applies `--light`/`--dark` and `--tty`.

## Exposing C++ to QML

Every service is a QML singleton in the `atlas` module (`QML_ELEMENT` and `QML_SINGLETON`,
through the `ATLAS_SINGLETON` macro in `src/util/singleton.hpp`), created by the engine the
first time QML uses it. Because all QML files belong to the `atlas` module, both C++
singletons and QML components are in scope across `qml/` without explicit relative or
self-imports:

| Name | Source | Role |
|------|--------|------|
| `AppController` | `app/appcontroller.cpp` | Preferences and remembered UI state. |
| `TabManager` | `app/tabmanager.cpp` | Tabs, splits, the current path of each pane. |
| `FileOperations` | `services/fileoperations.cpp` | Copy, move, trash, clipboard, undo and archives, through KIO jobs. See [File operations](file-operations.md). |
| `FileUtils` | `services/fileutils.cpp` | Formatting, path expansion and completion, MIME lookup. |
| `AppIntegration` | `services/appintegration.cpp` | Opening and running files, terminals, custom actions, Papirus. See [Opening files](opening-files.md). |
| `PlacesModel` | `models/placesmodel.cpp` | The sidebar's places and bookmarks, on `KFilePlacesModel`. |
| `DriveManager` | `models/drivemanager.cpp` | Drives and partitions through Solid. |
| `NetworkManager` | `services/networkmanager.cpp` | SFTP, SMB, FTP and WebDAV locations through KIO workers. |
| `PromptService` | `services/promptservice.cpp` | KIO's questions (copy conflicts, skip, host keys, SSL) for `KioPromptModal`, in place of KIO's widget dialogs. |
| `MimeService` | `services/mimeservice.cpp` | Default applications and Open With, through KService. |
| `MediaTools` | `services/mediatools.cpp` | `ffmpeg` and ImageMagick conversions. |
| `CatboxUploader` | `services/catboxuploader.cpp` | Uploads to catbox.moe and litterbox. |
| `GitManager` | `services/gitmanager.cpp` | Branch and status for the git modal. |
| `ShortcutManager` | `app/shortcutmanager.cpp` | The shortcut registry. See [Shortcuts](shortcuts.md). |
| `PapirusWatcher` | `theme/papiruswatcher.cpp` | Reloads icons when the Papirus folder colour changes. |
| `Colours` | `theme/colours.cpp` | The palette. See [Theming](theming.md). |
| `Tokens` | `theme/tokens.cpp` | Rounding, spacing, padding, sizes, fonts and motion. |
| `IconCatalog` | `theme/iconcatalog.cpp` | Searchable Material Symbols names for the icon picker. |
| `RunnerGame` | `misc/runnergame.cpp` | The offline runner game easter egg. |

`FileMetadata` (the properties dialog and preview panel), `FileSystemModel` and
`CircularIndicatorManager` are plain QML types, created per use. `SplitViewContainer`
creates one `FileSystemModel` per pane, so a split tab has two. Rows are
`FileSystemEntry` objects wrapping a `KFileItem`; each works out its icon with
`icons::forItem` (see [Theming](theming.md#file-and-application-icons)).

Two image providers are registered too: `image://icon/<name>` resolves theme icons (or an
icon file, when a folder's `.directory` names one by path) and `image://thumb/<path>`
produces thumbnails (see below).

## Threads

The UI thread runs QML and all model state. Anything that can block runs elsewhere and
hands its result back with a queued signal:

- Listing and watching folders is `KCoreDirLister`, whose KIO jobs run out of process.
  Recursive search and folder sizes run through `QtConcurrent`; results are dropped if the
  path or query changed in the meantime.
- File operations are KIO jobs. They report through the `OperationProgress` object that
  drives the operations modal and the status bar, and ask their questions through
  `PromptService`.
- External tools (`git`, `ffmpeg`, `ffprobe`, `magick`, `udisksctl`, archivers) run as
  `QProcess`es; uploads use `QNetworkAccessManager`.
- Thumbnails are a `QQuickAsyncImageProvider` on `KIO::PreviewJob`, so every thumbnailer
  KDE has installed (`kio-extras`, `ffmpegthumbs` and the rest) works. Results are cached
  in memory and on disk in `~/.cache/astra-atlas/atlas/thumbnails`.

## Where state lives

| What | Where |
|------|-------|
| Preferences, session state, shortcut overrides, hidden places and devices | `~/.config/astra-atlas/atlas.conf` (`QSettings("astra-atlas", "atlas")`) |
| Bookmarks | `~/.local/share/user-places.xbel`, shared with KDE. `~/.config/gtk-3.0/bookmarks` is read too. Both are watched for outside changes. |
| Recent files | `~/.local/share/recently-used.xbel` |
| Default applications | `~/.config/mimeapps.list` |
| User scripts | `~/.local/share/atlas/scripts` |
| Service menus | `~/.local/share/atlas/actions` and the shared locations in [Custom actions](custom-actions.md) |
| Thumbnails | `~/.cache/astra-atlas/atlas/thumbnails` |

The settings groups are:

- `session/`: state Atlas remembers on its own: last path, open tabs, view mode, zoom,
  sidebar width, show-hidden.
- `preferences/`: choices made in Preferences. `preferences/directoryViews` holds the
  per-folder view and sort as JSON when *directory-specific views* is on, and
  `preferences/transferEngine` and `preferences/customTransferCommand` the copy engine.
- `contextMenu/`: which optional context menu entries are shown.
- `shortcuts/bindings`: overrides only, as JSON (see [Shortcuts](shortcuts.md)).
- `places/`, `devices/`: hidden sidebar entries.

`AppController` and `TabManager` fall back to the old `caelestia/prism` keys when a key is
missing, so settings from before the rename still load.

## Easter eggs

`atlas://` addresses typed in the address bar go to
`AppIntegration.handleCustomProtocol`, which returns an id that `Main.qml` turns into a
hidden overlay (`VectorBloomOverlay`, `RunnerGameModal`). The addresses are obfuscated in
the source on purpose.
