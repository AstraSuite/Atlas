# Navigation

How a user moves around: the navigation bar at the top of each pane, and the three file
views below it.

## The navigation bar

`qml/components/navigation/NavigationBar.qml` is caelestia-shell's file dialog header:
round back, forward and up buttons, the location pill, the view modes as a connected button
group, and the preview and preferences buttons. The location pill has two modes:

1. **Breadcrumbs**, when idle: caelestia's `ButtonRow` of round `TextButton`s in an
   `AnimatedRepeater`, the current folder filled. Clicking an earlier segment navigates
   there; clicking the empty space after the path opens the address editor.
2. **Address editor** (`isEditingPath`), opened with `Ctrl+L` or `Alt+D`.

Search lives under the file view instead (see [Search](#search)).

### Address editor

`openAddressEdit()` fills the field with the current path and selects it. As the user
types, `FileUtils` does the work:

- `getPathSuggestions(input, cwd)` returns up to 30 `{ displayPath, isDir, icon }` entries
  for the dropdown. `~`, `~user`, `$VAR` and relative paths are understood.
- `getCompletedPath(input, cwd)` returns the full completion, or the longest common prefix
  of the suggestions. The remainder is drawn dimmed after the cursor; `Tab` or `→` accepts
  it.
- `expandPath(input, cwd)` resolves the final text when `commitPath()` navigates.

`commitPath()` also accepts `sftp://`, `smb://`, `ftp://` and `ssh://` addresses, which
are handed to `NetworkManager` to mount, and `atlas://` addresses (see
[Architecture](architecture.md#easter-eggs)).

While the dropdown is open the bar raises its `z` to 500 so the popup paints over the file
view. Anything that wraps the bar must not clip it.

### Search

`qml/components/search/FooterSearch.qml` is caelestia-shell's footer search. Typing any
printable key in a file view, `Ctrl+F` or `/` opens it: the field rises out of the window
frame under the files on its own blob, and hides again once it is empty and unfocused.

Its text is `FileSystemModel.searchQuery`. A non-empty query runs `performSearch` on a
worker thread: a case-insensitive substring match on file names, from the current folder
down, capped at 500 results. The walk skips hidden directories unless hidden files are
shown, and never follows directory symlinks, which would loop forever in places like Wine
prefixes. Results from an outdated query are dropped.

In the search field:

| Key | Effect |
|-----|--------|
| `Enter` | Select the first result and focus the view. |
| `↓` / `↑` | Step the selection in the view. |
| `Esc` | Clear the search and focus the view. |

In the view, `Backspace` clears an active search before it goes to the parent folder.
Navigating to another folder or switching tabs clears the search. Results can come from
any subfolder, so opening a result navigates by its absolute path.

`Ctrl+S` opens a separate pattern filter (`isFiltering`) that selects items matching a
wildcard pattern in the current folder.

## The file views

`SplitViewContainer` shows one view per pane, chosen by the tab's view mode:

| View | File | Root item |
|------|------|-----------|
| Grid (`Ctrl+1`) | `views/FileGridView.qml` | `GridView` |
| Details (`Ctrl+2`) | `views/FileDetailsView.qml` | `ListView` with resizable, reorderable columns |
| Compact (`Ctrl+3`) | `views/FileCompactView.qml` | `ListView` |

Each view handles its own keys in `Keys.onPressed`, and the three implementations are
kept in step by hand. A change to selection, key handling or drag behaviour in one view
almost always needs to go into the other two.

### Keys inside a view

These are not in the shortcut registry, because they must not fire while a text field has
focus:

| Key | Effect |
|-----|--------|
| Arrows, or `H` `J` `K` `L` with *Vim motions* on | Move the current item. |
| `Enter`, `→` | Open the current item. |
| `Backspace` | Go to the parent folder, or close an active search. |
| `/` | Open search. |
| `Space` | Preview the selected image or video in the media viewer. |
| Any other printable key | Open the search with that key. |

Vim motions are on by default (`preferences/vimMotions`) and can be turned off in
Preferences.

### Mouse

Single or double click to open is a preference (`session/singleClick`). Dragging on empty
space draws a rubber band; with *drag to scroll* on (`session/dragToScroll`), dragging
scrolls the view instead. A drag that starts on an item respects the current selection:
it drags all selected items, or only that one if it wasn't selected.

## Tabs and splits

`TabManager` holds the tabs; each `TabItem` has its own path, back/forward history and
view mode. `F3` splits the current tab into two panes, each with its own model and view;
`Ctrl+W` closes the focused pane first, then the tab. Tabs are restored at startup when
*restore tabs* is on, from `session/tabPaths` and `session/currentTab`.

## Terminal panel

`F4` (or `` Ctrl+` ``) opens a terminal under the files, in the current folder, when
[qmltermwidget](https://github.com/Swordfish90/qmltermwidget) is installed; without it, `F4`
opens your terminal app. `Shift+F4` always opens the terminal app.

- The shell follows the file view: moving to another local folder sends it a quoted `cd`, but
  only while it's idle at a prompt, and only for shells (sh, bash, zsh, fish and the like).
- Drag the panel's top edge to resize it. `exit` or `Ctrl+D` closes it; the next `F4` starts a
  fresh shell.
- `Ctrl+Shift+C` and `Ctrl+Shift+V` copy and paste. While the terminal has focus, Atlas's own
  shortcuts stand aside, so `Ctrl+C`, `Delete`, `Esc` and the rest reach the shell.
- **Preferences → Scripts & Tools → Terminal Panel** sets what it runs: empty for your login
  shell, a shell (`fish`, `zsh -l`), or any command (`tmux new -A -s files`). A command with
  shell syntax (`;`, `&&`, `$VAR`) runs through `sh -c`.
- Its colours come from Atlas's palette, with Caelestia's terminal colours when the scheme has
  them. A theme change reaches it after Atlas restarts.
