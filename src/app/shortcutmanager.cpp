#include "shortcutmanager.hpp"

#include "util/qthelpers.hpp"
#include "util/settings.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace atlas {

namespace {

struct Action {
    QString id;
    QString label;
    QString description;
    QString category;
    QString icon;
    QStringList defaults;
};

// Order defines the grouping order in the settings UI.
const QList<Action>& actions() {
    static const QList<Action> list = {
    { QStringLiteral("app.preferences"), QStringLiteral("Open Preferences"), QStringLiteral("Open the settings dialog"), QStringLiteral("Application"), QStringLiteral("settings"), { QStringLiteral("Ctrl+,"), QStringLiteral("Ctrl+.") } },
    { QStringLiteral("app.fullscreen"), QStringLiteral("Toggle Full Screen"), QStringLiteral("Switch between full screen and windowed mode"), QStringLiteral("Application"), QStringLiteral("fullscreen"), { QStringLiteral("F11"), QStringLiteral("Shift+F11") } },
    { QStringLiteral("nav.back"), QStringLiteral("Go Back"), QStringLiteral("Navigate to the previously visited folder"), QStringLiteral("Navigation"), QStringLiteral("arrow_back"), { QStringLiteral("Alt+Left") } },
    { QStringLiteral("nav.forward"), QStringLiteral("Go Forward"), QStringLiteral("Navigate to the next visited folder"), QStringLiteral("Navigation"), QStringLiteral("arrow_forward"), { QStringLiteral("Alt+Right") } },
    { QStringLiteral("nav.parent"), QStringLiteral("Go to Parent Folder"), QStringLiteral("Navigate up one directory level"), QStringLiteral("Navigation"), QStringLiteral("arrow_upward"), { QStringLiteral("Alt+Up") } },
    { QStringLiteral("nav.home"), QStringLiteral("Go Home"), QStringLiteral("Navigate to the home directory"), QStringLiteral("Navigation"), QStringLiteral("home"), { QStringLiteral("Alt+Home") } },
    { QStringLiteral("nav.search"), QStringLiteral("Search"), QStringLiteral("Filter the files in the current folder"), QStringLiteral("Navigation"), QStringLiteral("search"), { QStringLiteral("Ctrl+F"), QStringLiteral("F9"), QStringLiteral("Shift+F9") } },
    { QStringLiteral("nav.searchSubfolders"), QStringLiteral("Search Subfolders"), QStringLiteral("Search the current folder and every folder inside it"), QStringLiteral("Navigation"), QStringLiteral("manage_search"), { QStringLiteral("Ctrl+Shift+F") } },
    { QStringLiteral("nav.address"), QStringLiteral("Edit Location"), QStringLiteral("Type a path directly in the address bar"), QStringLiteral("Navigation"), QStringLiteral("edit_location"), { QStringLiteral("Ctrl+L"), QStringLiteral("Alt+D") } },
    { QStringLiteral("tabs.new"), QStringLiteral("New Tab"), QStringLiteral("Open a new tab"), QStringLiteral("Tabs"), QStringLiteral("tab"), { QStringLiteral("Ctrl+T") } },
    { QStringLiteral("tabs.close"), QStringLiteral("Close Tab / Pane"), QStringLiteral("Close the current tab or split pane"), QStringLiteral("Tabs"), QStringLiteral("tab_close"), { QStringLiteral("Ctrl+W") } },
    { QStringLiteral("tabs.next"), QStringLiteral("Next Tab"), QStringLiteral("Switch to the next tab"), QStringLiteral("Tabs"), QStringLiteral("chevron_right"), { QStringLiteral("Ctrl+Tab") } },
    { QStringLiteral("tabs.previous"), QStringLiteral("Previous Tab"), QStringLiteral("Switch to the previous tab"), QStringLiteral("Tabs"), QStringLiteral("chevron_left"), { QStringLiteral("Ctrl+Shift+Tab") } },
    { QStringLiteral("file.newFile"), QStringLiteral("New File"), QStringLiteral("Create an empty file in the current folder"), QStringLiteral("File Operations"), QStringLiteral("note_add"), { QStringLiteral("Ctrl+N") } },
    { QStringLiteral("file.newFolder"), QStringLiteral("New Folder"), QStringLiteral("Create a folder in the current folder"), QStringLiteral("File Operations"), QStringLiteral("create_new_folder"), { QStringLiteral("Ctrl+Shift+N"), QStringLiteral("F10"), QStringLiteral("Shift+F10") } },
    { QStringLiteral("file.rename"), QStringLiteral("Rename"), QStringLiteral("Rename the selected file or folder"), QStringLiteral("File Operations"), QStringLiteral("drive_file_rename_outline"), { QStringLiteral("F2"), QStringLiteral("Shift+F2") } },
    { QStringLiteral("file.trash"), QStringLiteral("Move to Trash"), QStringLiteral("Move the selection to the trash"), QStringLiteral("File Operations"), QStringLiteral("delete"), { QStringLiteral("Delete") } },
    { QStringLiteral("file.deletePermanent"), QStringLiteral("Delete Permanently"), QStringLiteral("Delete the selection without the trash"), QStringLiteral("File Operations"), QStringLiteral("delete_forever"), { QStringLiteral("Shift+Delete") } },
    { QStringLiteral("file.properties"), QStringLiteral("Properties"), QStringLiteral("Show properties of the selected item"), QStringLiteral("File Operations"), QStringLiteral("info"), { QStringLiteral("Alt+Return") } },
    { QStringLiteral("edit.copy"), QStringLiteral("Copy"), QStringLiteral("Copy the selection to the clipboard"), QStringLiteral("Editing"), QStringLiteral("content_copy"), { QStringLiteral("Ctrl+C") } },
    { QStringLiteral("edit.cut"), QStringLiteral("Cut"), QStringLiteral("Cut the selection to the clipboard"), QStringLiteral("Editing"), QStringLiteral("content_cut"), { QStringLiteral("Ctrl+X") } },
    { QStringLiteral("edit.paste"), QStringLiteral("Paste"), QStringLiteral("Paste clipboard contents into the current folder"), QStringLiteral("Editing"), QStringLiteral("content_paste"), { QStringLiteral("Ctrl+V") } },
    { QStringLiteral("edit.undo"), QStringLiteral("Undo"), QStringLiteral("Undo the last file operation"), QStringLiteral("Editing"), QStringLiteral("undo"), { QStringLiteral("Ctrl+Z") } },
    { QStringLiteral("edit.redo"), QStringLiteral("Redo"), QStringLiteral("Redo the last undone file operation"), QStringLiteral("Editing"), QStringLiteral("redo"), { QStringLiteral("Ctrl+Shift+Z"), QStringLiteral("Ctrl+Y") } },
    { QStringLiteral("edit.selectAll"), QStringLiteral("Select All"), QStringLiteral("Select every item in the current folder"), QStringLiteral("Selection"), QStringLiteral("select_all"), { QStringLiteral("Ctrl+A") } },
    { QStringLiteral("edit.clearSelection"), QStringLiteral("Clear Selection"), QStringLiteral("Deselect all items"), QStringLiteral("Selection"), QStringLiteral("deselect"), { QStringLiteral("Ctrl+Shift+A"), QStringLiteral("Ctrl+D") } },
    { QStringLiteral("edit.invertSelection"), QStringLiteral("Invert Selection"), QStringLiteral("Select everything that is not selected"), QStringLiteral("Selection"), QStringLiteral("flip"), { QStringLiteral("Ctrl+I") } },
    { QStringLiteral("edit.selectByPattern"), QStringLiteral("Select by Pattern"), QStringLiteral("Select items matching a wildcard pattern"), QStringLiteral("Selection"), QStringLiteral("filter_alt"), { QStringLiteral("Ctrl+S") } },
    { QStringLiteral("view.grid"), QStringLiteral("Grid View"), QStringLiteral("Display items as a grid of thumbnails"), QStringLiteral("View"), QStringLiteral("grid_view"), { QStringLiteral("Ctrl+1") } },
    { QStringLiteral("view.details"), QStringLiteral("Details View"), QStringLiteral("Display items as a details list"), QStringLiteral("View"), QStringLiteral("view_list"), { QStringLiteral("Ctrl+2") } },
    { QStringLiteral("view.compact"), QStringLiteral("Compact View"), QStringLiteral("Display items as a compact list"), QStringLiteral("View"), QStringLiteral("view_agenda"), { QStringLiteral("Ctrl+3") } },
    { QStringLiteral("view.toggleHidden"), QStringLiteral("Show Hidden Files"), QStringLiteral("Toggle visibility of hidden dotfiles"), QStringLiteral("View"), QStringLiteral("visibility"), { QStringLiteral("Ctrl+H"), QStringLiteral("Alt+.") } },
    { QStringLiteral("view.split"), QStringLiteral("Toggle Split View"), QStringLiteral("Split or unsplit the current tab"), QStringLiteral("View"), QStringLiteral("vertical_split"), { QStringLiteral("F3"), QStringLiteral("Shift+F3") } },
    { QStringLiteral("view.refresh"), QStringLiteral("Refresh"), QStringLiteral("Reload the current folder listing"), QStringLiteral("View"), QStringLiteral("refresh"), { QStringLiteral("F5"), QStringLiteral("Shift+F5"), QStringLiteral("Ctrl+R") } },
    { QStringLiteral("view.previewPanel"), QStringLiteral("Toggle Preview Panel"), QStringLiteral("Show or hide the preview panel"), QStringLiteral("View"), QStringLiteral("preview"), { QStringLiteral("F1"), QStringLiteral("Shift+F1"), QStringLiteral("Alt+P") } },
    { QStringLiteral("view.previewMedia"), QStringLiteral("Preview Media"), QStringLiteral("Open the selected media file in the viewer"), QStringLiteral("View"), QStringLiteral("play_circle"), { QStringLiteral("Space") } },
    { QStringLiteral("view.zoomIn"), QStringLiteral("Zoom In"), QStringLiteral("Increase the icon size"), QStringLiteral("View"), QStringLiteral("zoom_in"), { QStringLiteral("Ctrl+="), QStringLiteral("Ctrl++") } },
    { QStringLiteral("view.zoomOut"), QStringLiteral("Zoom Out"), QStringLiteral("Decrease the icon size"), QStringLiteral("View"), QStringLiteral("zoom_out"), { QStringLiteral("Ctrl+-") } },
    { QStringLiteral("view.zoomReset"), QStringLiteral("Reset Zoom"), QStringLiteral("Restore the default icon size"), QStringLiteral("View"), QStringLiteral("zoom_out_map"), { QStringLiteral("Ctrl+0") } },
    { QStringLiteral("tools.terminal"), QStringLiteral("Open in Terminal"), QStringLiteral("Launch a terminal in the current folder"), QStringLiteral("Tools"), QStringLiteral("terminal"), { QStringLiteral("Shift+F4"), QStringLiteral("Ctrl+Alt+T") } },
    { QStringLiteral("view.terminalPanel"), QStringLiteral("Toggle Terminal Panel"), QStringLiteral("Show or hide the terminal under the files, in the current folder"), QStringLiteral("View"), QStringLiteral("terminal"), { QStringLiteral("F4"), QStringLiteral("Ctrl+`") } },
    };
    return list;
}

const Action* findAction(const QString& id) {
    for (const Action& a : actions()) {
        if (a.id == id)
            return &a;
    }
    return nullptr;
}

QStringList normalizeAll(const QStringList& seqs) {
    QStringList out;
    for (const QString& s : seqs) {
        const QString n = native::normalizeKeySequence(s);
        if (!n.isEmpty() && !out.contains(n))
            out.append(n);
    }
    return out;
}

QStringList canonicalDefaults(const QString& id) {
    const Action* a = findAction(id);
    return a ? normalizeAll(a->defaults) : QStringList {};
}

} // namespace

ShortcutManager::ShortcutManager() {
    const auto doc = QJsonDocument::fromJson(settings::value(QStringLiteral("shortcuts/bindings")).toString().toUtf8());
    const QJsonObject saved = doc.object();
    for (auto it = saved.begin(); it != saved.end(); ++it) {
        if (!it.value().isArray() || !findAction(it.key()))
            continue;
        QStringList seqs;
        for (const QJsonValue& v : it.value().toArray())
            seqs.append(v.toString());
        const QStringList list = normalizeAll(seqs);
        if (!list.isEmpty())
            m_overrides.insert(it.key(), list);
    }
}

QStringList ShortcutManager::effective(const QString& id) const {
    return m_overrides.contains(id) ? m_overrides.value(id) : canonicalDefaults(id);
}

QVariantMap ShortcutManager::bindings() const {
    QVariantMap map;
    for (const Action& a : actions())
        map.insert(a.id, effective(a.id));
    return map;
}

QVariantList ShortcutManager::shortcuts() const {
    QVariantList list;
    for (const Action& a : actions()) {
        list.append(QVariantMap {
            { QStringLiteral("id"), a.id },
            { QStringLiteral("label"), a.label },
            { QStringLiteral("description"), a.description },
            { QStringLiteral("category"), a.category },
            { QStringLiteral("icon"), a.icon },
            { QStringLiteral("sequences"), effective(a.id) },
            { QStringLiteral("defaults"), a.defaults },
            { QStringLiteral("modified"), m_overrides.contains(a.id) },
        });
    }
    return list;
}

void ShortcutManager::setSuspended(bool suspended) {
    if (m_suspended == suspended)
        return;
    m_suspended = suspended;
    Q_EMIT suspendedChanged();
}

void ShortcutManager::setRecording(bool recording) {
    if (m_recording == recording)
        return;
    m_recording = recording;
    Q_EMIT recordingChanged();
}

void ShortcutManager::persist() const {
    if (m_overrides.isEmpty()) {
        settings::remove(QStringLiteral("shortcuts/bindings"));
        return;
    }
    QJsonObject obj;
    for (auto it = m_overrides.begin(); it != m_overrides.end(); ++it)
        obj.insert(it.key(), QJsonArray::fromStringList(it.value()));
    settings::set(QStringLiteral("shortcuts/bindings"), QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact)));
}

// Stores an override without emitting; matching the defaults clears it.
void ShortcutManager::applyOverride(const QString& id, const QStringList& seqs) {
    if (!findAction(id))
        return;
    const QStringList clean = normalizeAll(seqs);
    if (clean == canonicalDefaults(id))
        m_overrides.remove(id);
    else
        m_overrides.insert(id, clean);
    persist();
}

QStringList ShortcutManager::sequencesFor(const QString& id) const {
    return effective(id);
}

bool ShortcutManager::hasOverride(const QString& id) const {
    return m_overrides.contains(id);
}

bool ShortcutManager::setSequences(const QString& id, const QStringList& seqs) {
    if (!findAction(id))
        return false;
    applyOverride(id, seqs);
    Q_EMIT shortcutsChanged();
    return true;
}

bool ShortcutManager::addSequence(const QString& id, const QString& seq) {
    const QString n = native::normalizeKeySequence(seq);
    if (n.isEmpty() || !findAction(id))
        return false;
    QStringList list = effective(id);
    if (list.contains(n))
        return false;
    list.append(n);
    applyOverride(id, list);
    Q_EMIT shortcutsChanged();
    return true;
}

bool ShortcutManager::removeSequence(const QString& id, const QString& seq) {
    const QString n = native::normalizeKeySequence(seq);
    if (n.isEmpty() || !findAction(id))
        return false;
    QStringList list = effective(id);
    if (!list.removeOne(n))
        return false;
    applyOverride(id, list);
    Q_EMIT shortcutsChanged();
    return true;
}

void ShortcutManager::resetAction(const QString& id) {
    if (m_overrides.remove(id) > 0) {
        persist();
        Q_EMIT shortcutsChanged();
    }
}

void ShortcutManager::resetAll() {
    if (m_overrides.isEmpty())
        return;
    m_overrides.clear();
    persist();
    Q_EMIT shortcutsChanged();
}

QVariantList ShortcutManager::conflicts(const QString& id, const QStringList& seqs) const {
    const QStringList normalized = normalizeAll(seqs);
    QVariantList result;
    if (normalized.isEmpty())
        return result;
    for (const Action& a : actions()) {
        if (a.id == id)
            continue;
        const QStringList eff = effective(a.id);
        QStringList hit;
        for (const QString& n : normalized) {
            if (eff.contains(n))
                hit.append(n);
        }
        if (!hit.isEmpty())
            result.append(QVariantMap { { QStringLiteral("id"), a.id }, { QStringLiteral("label"), a.label }, { QStringLiteral("sequences"), hit } });
    }
    return result;
}

bool ShortcutManager::reassign(const QString& id, const QString& seq) {
    const QString n = native::normalizeKeySequence(seq);
    if (n.isEmpty() || !findAction(id))
        return false;
    bool changed = false;
    for (const Action& a : actions()) {
        if (a.id == id)
            continue;
        QStringList eff = effective(a.id);
        if (eff.removeAll(n) > 0) {
            applyOverride(a.id, eff);
            changed = true;
        }
    }
    QStringList list = effective(id);
    if (!list.contains(n)) {
        list.append(n);
        applyOverride(id, list);
        changed = true;
    }
    if (changed)
        Q_EMIT shortcutsChanged();
    return changed;
}

QString ShortcutManager::sequenceFromKey(int key, int modifiers) const {
    return native::keySequenceFromKey(key, modifiers);
}

bool ShortcutManager::isAcceptable(const QString& seq) const {
    return !native::normalizeKeySequence(seq).isEmpty();
}

bool ShortcutManager::isBareKey(const QString& seq) const {
    return native::isBareKeySequence(seq);
}

} // namespace atlas
