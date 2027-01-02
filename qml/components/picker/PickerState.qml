// Adapted from caelestia-shell (30089ef7, components/filedialog/DialogState.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.

import QtQuick

// What the picker shows and has chosen. Selection is kept as paths and the
// details the footer shows, so a folder refresh can't leave it dangling.
QtObject {
    id: root

    property list<string> cwd
    property var cwdStack: []
    property bool showHidden
    property string search
    // Off: the search filters the open folder. On: it searches every subfolder too.
    property bool searchSubfolders
    // 0 icons, 1 details, 2 compact, as in the file manager.
    property int viewMode
    // Icon size, shared with the file manager's zoom (48 to 180).
    property real zoom: 80
    // [{ path, name, isDir, size, mime }], the last one being "current".
    property var selected: []

    readonly property bool save: Picker.mode === "save"
    readonly property bool folderMode: Picker.mode === "folder"
    readonly property string cwdPath: cwd.join("/") || "/"
    readonly property var selectedPath: selected.length > 0 ? selected[selected.length - 1] : null
    // Listing search results from every subfolder rather than the folder.
    readonly property bool deepSearching: searchSubfolders && !save && search.trim().length > 0

    readonly property string confirmLabel: {
        if (Picker.acceptLabel.length > 0)
            return Picker.acceptLabel;
        if (save)
            return replacing ? qsTr("Replace") : qsTr("Save");
        return qsTr("Select");
    }

    // The paths accepting would return, or [] when it can't yet.
    readonly property var choice: {
        if (save) {
            if (search.length === 0 || search.indexOf("/") !== -1)
                return [];
            return [(cwdPath === "/" ? "" : cwdPath) + "/" + search];
        }
        if (folderMode)
            return [selectedPath && selectedPath.isDir ? selectedPath.path : cwdPath];
        const files = selected.filter(e => !e.isDir).map(e => e.path);
        return Picker.multiple ? files : files.slice(-1);
    }
    readonly property bool selectionValid: choice.length > 0
    readonly property bool replacing: save && selectionValid && Picker.exists(choice[0])

    // Saving: a file's name, to save over it (the name field takes it).
    signal nameRequested(string name)

    function pickName(name: string): void {
        nameRequested(name);
    }

    function accept(): void {
        if (selectionValid)
            Picker.accept(choice);
    }

    function cdInto(dir: string): void {
        if (!dir)
            return;
        cwdStack = [...cwdStack, [...cwd]];
        cwd = [...cwd, dir];
    }

    function cdUp(): void {
        if (cwd.length <= 1)
            return;
        cwdStack = [...cwdStack, [...cwd]];
        cwd = cwd.slice(0, -1);
    }

    function cdTo(dir: list<string>): void {
        cwdStack = [...cwdStack, [...cwd]];
        cwd = dir;
    }

    function cdToPath(path: string): void {
        cdTo(splitPath(path));
    }

    function zoomIn(): void {
        zoom = Math.min(180, zoom + 16);
    }

    function zoomOut(): void {
        zoom = Math.max(48, zoom - 16);
    }

    function cdBack(): void {
        if (cwdStack.length === 0)
            return;
        cwd = cwdStack[cwdStack.length - 1];
        cwdStack = cwdStack.slice(0, -1);
    }

    function splitPath(path: string): list<string> {
        // "/home/me" -> ["", "home", "me"], as caelestia keeps it.
        const parts = path.replace(/\/+$/, "").split("/");
        return parts.length > 0 ? parts : [""];
    }

    function describe(entry): var {
        return {
            path: entry.path,
            name: entry.name,
            isDir: entry.isDir,
            size: entry.formattedSize,
            mime: entry.mimeDescription
        };
    }

    // add: keep the others selected (Ctrl-click, when picking several).
    function select(entry, add: bool): void {
        if (!entry) {
            selected = [];
            return;
        }
        if (add && Picker.multiple) {
            const kept = selected.filter(e => e.path !== entry.path);
            selected = kept.length < selected.length ? kept : [...selected, describe(entry)];
            return;
        }
        if (selectedPath && selectedPath.path === entry.path && selected.length === 1)
            return;
        selected = [describe(entry)];
    }

    function isSelected(path: string): bool {
        return selected.some(e => e.path === path);
    }
}
