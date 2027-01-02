# Picking files for another program

`atlas --pick` opens a file chooser instead of the file manager: caelestia-shell's file
dialog, with Atlas's file model, icons and thumbnails behind it. Portal backends such as
Wormhole use it for `org.freedesktop.impl.portal.FileChooser`, and scripts can too.

```sh
atlas --pick open --multiple --filter 'Images|*.png;*.jpg' --filter 'All files|*' -d ~/Pictures
atlas --pick save --name report.pdf -d ~/Documents
atlas --pick folder
```

## Options

| Option | Meaning |
|---|---|
| `--pick open\|save\|folder` | What to choose: existing files, a name to save as, or a folder. |
| `--multiple` | Let `open` return more than one file; Ctrl-click adds to the selection. |
| `--title <text>` | Window title. |
| `--accept-label <text>` | Label for the accept button, in place of Select or Save. |
| `--filter 'Label\|glob;glob'` | A file type to offer. Repeat it for more; the footer then has a menu to switch. |
| `--current-filter <n>` | Which `--filter` to start on, counting from 0. |
| `--name <name>` | File name to suggest when saving. |
| `-d <dir>` | Folder to start in. |

Globs match the whole file name (`*.tar.gz`, `Makefile`). A bare suffix (`png`) still
means `*.png`.

## Result

On accepting, Atlas prints each chosen file as a `file://` URI, percent-encoded, one per
line on stdout, and exits 0. Cancelling, pressing Esc with nothing selected, or closing the
window prints nothing and exits 1. Nothing else is written to stdout; logs go to stderr.

- **open** returns the selected files. Double-clicking a file picks it; a folder opens.
- **save** returns the current folder joined with the name typed. Picking an existing file
  fills in its name, and the button turns into Replace. Atlas doesn't write the file.
- **folder** returns the selected folder, or the folder shown when none is selected.

## Where it lives

- `src/app/cli.*` parses the options, and `src/services/picker.*` (the `Picker` singleton)
  holds them for QML and prints the result.
- `qml/PickerWindow.qml` is the window, loaded in place of `Main.qml` when `--pick` is
  given. The parts under `qml/components/picker/` follow caelestia-shell's
  `components/filedialog/` file for file.
