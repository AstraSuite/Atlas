#pragma once

// Command-line options, parsed before Qt starts and read by the services
// that care about them as the QML engine creates them.

#include <QString>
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
};

const Options& options();

// Parses argv. Exits the process for --help, --version and bad options.
void parse(int argc, char** argv, const QString& version);

} // namespace atlas::cli
