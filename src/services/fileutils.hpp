#pragma once

// FileUtils: path, size, date and icon helpers for QML.

#include "util/singleton.hpp"

#include <QDateTime>
#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class FileUtils : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(FileUtils)

    Q_PROPERTY(QString home READ home CONSTANT)
    Q_PROPERTY(QString pictures READ pictures CONSTANT)
    Q_PROPERTY(QString videos READ videos CONSTANT)
    Q_PROPERTY(QString documents READ documents CONSTANT)
    Q_PROPERTY(QString downloads READ downloads CONSTANT)
    Q_PROPERTY(QString music READ music CONSTANT)
    Q_PROPERTY(QString desktop READ desktop CONSTANT)

public:
    enum DateFormat { SystemLocale, Iso, LongLocale, Custom };
    Q_ENUM(DateFormat)
    enum FolderCount { FolderCountNever, FolderCountLocalOnly, FolderCountAlways };
    Q_ENUM(FolderCount)

    [[nodiscard]] QString home() const;
    [[nodiscard]] QString pictures() const;
    [[nodiscard]] QString videos() const;
    [[nodiscard]] QString documents() const;
    [[nodiscard]] QString downloads() const;
    [[nodiscard]] QString music() const;
    [[nodiscard]] QString desktop() const;

    Q_INVOKABLE QString formatSize(qint64 bytes) const;
    Q_INVOKABLE QString formatDateTime(const QDateTime& dt, int format = -1) const;
    Q_INVOKABLE bool shouldThumbnail(bool isImage, bool isVideo, qint64 size) const;
    Q_INVOKABLE QString shortenHome(const QString& path) const;
    Q_INVOKABLE QString toLocalFile(const QUrl& url) const;
    Q_INVOKABLE QString baseName(const QString& path) const;
    Q_INVOKABLE QVariantList describePaths(const QStringList& paths) const;
    Q_INVOKABLE QString freeSpaceFor(const QString& path) const;
    Q_INVOKABLE QVariantList templates() const;
    Q_INVOKABLE bool isImage(const QString& path) const;
    Q_INVOKABLE bool isVideo(const QString& path) const;
    Q_INVOKABLE bool isAudio(const QString& path) const;
    Q_INVOKABLE QString iconForName(const QString& name, const QString& fallback = {}) const;
    Q_INVOKABLE QString iconForFile(const QString& name, bool isDir, const QString& mimeType) const;
    Q_INVOKABLE QString mimeTypeForFile(const QString& path) const;
    Q_INVOKABLE QString expandPath(const QString& input, const QString& currentDir = {}) const;
    Q_INVOKABLE QVariantList getPathSuggestions(const QString& input, const QString& currentDir) const;
    Q_INVOKABLE QString getCompletedPath(const QString& input, const QString& currentDir) const;
    Q_INVOKABLE int queryKeyboardModifiers() const;

private:
    FileUtils() = default;
};

} // namespace atlas
