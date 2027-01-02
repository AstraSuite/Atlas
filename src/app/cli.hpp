#pragma once

// Command-line options, parsed before Qt starts and read by the services
// that care about them as the QML engine creates them.

#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

namespace atlas::cli {

struct Options {
    // Folder to open: [path] or --directory, already resolved.
    QString initialDir;
    bool showHidden = false;
    // true for --light, false for --dark.
    std::optional<bool> forceLight;
    // --tty: the TTY look for this run, whatever the preference says.
    bool forceTty = false;
    // --split <dir>: open the tab split, with this folder on the right.
    QString splitDir;
    // --new-window: only the folders given, and this window's tabs are not
    // saved as the session (a tab detached from another window).
    bool newWindow = false;

    // --pick: Atlas as a file chooser for another program (a portal
    // backend, a script). Empty when Atlas runs as a file manager.
    struct PickFilter {
        QString label;
        QStringList patterns;
    };
    QString pickMode; // "open", "save" or "folder"
    bool pickMultiple = false;
    QString pickTitle;
    QString pickAcceptLabel;
    QList<PickFilter> pickFilters;
    int pickCurrentFilter = 0;
    QString pickName;
};

const Options& options();

// Parses argv. Exits the process for --help, --version and bad options.
void parse(int argc, char** argv, const QString& version);

} // namespace atlas::cli
