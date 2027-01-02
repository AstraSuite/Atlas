# Contributing to Atlas

Thank you for contributing. This page describes how to set up a development build, what CI
checks, and the conventions the codebase follows.

## Setting up

You need CMake, a C++20 compiler, and the Qt 6 and KDE Frameworks 6 development packages
listed in the [README](../README.md).

```sh
git clone https://github.com/AstraSuite/Atlas
cd Atlas
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

The binary lands in `build/atlas`. `CMakeLists.txt` globs the sources: every `.cpp` under
`src/`, every `.qml` and `.js` file under `qml/` and every asset is compiled into the
`atlas` QML module, so a new file only needs a re-run of `cmake -B build`. Header basenames
must be unique across `src/`, because qmltyperegistrar includes headers by file name.

Run the tests with `ctest --test-dir build`.

## Running your build

```sh
./build/atlas                 # opens the startup directory from Preferences
./build/atlas ~/Downloads     # or a given folder; a file opens its parent
./build/atlas --dark --hidden # force the dark palette and show dotfiles
```

Your development build shares settings with an installed Atlas
(`~/.config/astra-atlas/atlas.conf`), so a change to how settings are written affects both.

## Version

Git tags are the single source of truth. `cmake/version.cmake` stamps the highest `vX.Y.Z`
tag reachable from `HEAD` (without the `v`) into the binary, and configure re-runs when the
tags or `HEAD` move, so an incremental build picks up a new tag without a clean.

Without a tag the version falls back to `0.0.<YYYYMMDD>` of the last commit. A source
archive has no git history, so set `ATLAS_VERSION=X.Y.Z` to pin it, as the release
PKGBUILD does.

## CI

`.github/workflows/build.yml` builds on Arch Linux, then starts Atlas offscreen for 20
seconds and fails on any QML error or binding loop in the log. Run the same check before
opening a pull request:

```sh
QT_QPA_PLATFORM=offscreen QT_ASSUME_STDERR_HAS_CONSOLE=1 timeout 20 ./build/atlas "$HOME" > run.log 2>&1
grep -aiE '\.qml:[0-9]+.*(error|is not a type|Cannot |Unable to assign|TypeError|is ambiguous)|failed to load component|binding loop' run.log
```

`cmake --build build --target atlas_qmllint` lints every QML file, including dialogs the
startup check never opens.

No output from `grep` means it passes. This only catches errors at startup: code in a
dialog or a menu runs when it is opened, so open what you changed.

Pushing a `v*` tag runs `release.yml`, which publishes the binary and a source tarball as a
GitHub release with generated notes.

## Making a change

1. Branch off `main`.
2. Keep each change to one feature or fix. A new preference usually touches three places:
   a `Q_PROPERTY` in `src/app/appcontroller.hpp`, the code reading it, and its row in
   `PreferencesModal.qml`. A new global shortcut is described in
   [Shortcuts](shortcuts.md#adding-an-action).
3. Try it in the real app, in light and dark, and in each view mode it affects.
4. Open a pull request against `AstraSuite/Atlas`. Describe what changed for the user, and
   add a screenshot for anything visual.

### Commit messages

Commits use a conventional prefix and a lower-case summary of the result:

```
feat: go to parent folder with Backspace
fix: launch Terminal=true apps (e.g. micro) inside a terminal emulator
refactor: strip picker mode from Atlas
```

Use `feat`, `fix`, `perf`, `refactor`, `docs` or `chore`. The body, when there is one,
explains why and what a user will notice.

## Code conventions

### Comments

Comments explain why code is there or how something non-obvious works, not what the next
line does. A spec quirk, a workaround for a Qt or `xdg-open` behaviour, or a reason a
simpler approach fails is worth a comment. Longer explanations belong in `docs/`.

### C++

- QObjects QML sees live under `src/app`, `src/models`, `src/services` and `src/theme`. See
  [Architecture](architecture.md).
- New services are QML singletons (`QML_ELEMENT` and `QML_SINGLETON`, or the
  `ATLAS_SINGLETON` macro when other C++ code needs the instance). Because all QML files
  belong to the `atlas` module under `QTP0004`, they are in scope across `qml/` without
  relative directory imports or `import atlas`.
- Use KDE Frameworks for file work: `KFileItem` for entries, KIO jobs for copying, moving,
  listing and opening, Solid for drives, KService for applications. A KIO job that may ask
  the user something goes through `attachPrompts(job)` so its question reaches
  `KioPromptModal`, never a widget dialog.
- Settings go through `atlas::settings` (`src/util/settings.hpp`), which wraps
  `QSettings("astra-atlas", "atlas")` so `atlas.conf` keeps its format. Group keys under
  `session/` (remembered state), `preferences/` (user choices), or the feature's own group.
  Structured values are stored as compact JSON strings.
- Filesystem walks and other blocking work run through `QtConcurrent` or a job, then hand
  results back with a queued signal. Check the result is still wanted before applying it
  (see the search in `FileSystemModel`).
- Paths passed to a shell are quoted with `process::shellQuote`. Prefer a `QProcess` with an
  argument list over `sh -c`.
- Keep the build free of warnings.

### QML

- Follow the component library before writing new controls: `StyledRect`, `StyledText`,
  `MaterialIcon`, `StateLayer`, `IconButton`, `TextButton`, `IconTextButton`, `ButtonRow`,
  `AnimatedRepeater`, `ToggleRow`, `Menu`/`MenuItem` and the fading containers in
  `components/containers`. Where caelestia-shell has a component for the job, port it
  rather than writing a new one.
- Use `Colours.palette.*` and `Tokens.*` (rounding, spacing, padding, font, anim) instead
  of literal colours, sizes and durations. See [Theming](theming.md).
- Interface text goes through `qsTr()`.
- The three file views (`FileGridView`, `FileDetailsView`, `FileCompactView`) duplicate
  their key handling and selection logic. A change to one almost always belongs in all
  three.

## Licensing

Atlas is GPLv3, and contributions are accepted under the same license. It derives design
tokens, components and animations from [Caelestia Shell](https://github.com/caelestia-dots/shell);
when porting a piece from it, start the file with the "Adapted from caelestia-shell
(revision, path)" header the other ports carry. Bundled fonts and M3Shapes keep their own
licenses, listed in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).
