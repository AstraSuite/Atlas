#pragma once

// Small Qt facilities shared by several services: application setup, key
// sequences, QLocale date formatting, the clipboard and native drags.

#include <QSize>
#include <QString>
#include <QStringList>
#include <cstdint>
#include <functional>

namespace atlas::native {

struct ClipboardState {
    QStringList files;
    bool cut = false;
    QString imagePngBase64;
};

// Application lifecycle
void preApplicationSetup();
void setupApplication(const QString& version);

// QKeySequence, for the shortcut registry
QString normalizeKeySequence(const QString& sequence);
QString keySequenceFromKey(int key, int modifiers);
bool isBareKeySequence(const QString& sequence);

// Misc
QString formatDateTime(std::int64_t msecs, int format, const QString& pattern);
int queryKeyboardModifiers();
QSize imageSize(const QString& path);

// Clipboard
void clipboardWatch(std::function<void()> onChange);
void clipboardSetFiles(const QStringList& paths, bool cut);
void clipboardSetText(const QString& text);
ClipboardState clipboardRead();

// Starts a drag of local files on the next event loop turn and calls
// onFinished once it ends.
void startNativeDrag(const QStringList& paths, int cardWidth, int cardHeight, int iconSize, std::function<void()> onFinished);

} // namespace atlas::native
