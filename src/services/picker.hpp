#pragma once

// Picker: Atlas as a file chooser for another program (atlas --pick). The
// chosen files go to stdout as file:// URIs, one per line, and the exit
// code says whether the user accepted (0) or cancelled (1).

#include "util/singleton.hpp"

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class Picker : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(Picker)

    // Whether Atlas was started as a chooser.
    Q_PROPERTY(bool active READ active CONSTANT)
    // "open", "save" or "folder".
    Q_PROPERTY(QString mode READ mode CONSTANT)
    Q_PROPERTY(bool multiple READ multiple CONSTANT)
    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString acceptLabel READ acceptLabel CONSTANT)
    Q_PROPERTY(QString suggestedName READ suggestedName CONSTANT)
    // [{ label, patterns }], and the one in use.
    Q_PROPERTY(QVariantList filters READ filters CONSTANT)
    Q_PROPERTY(int currentFilter READ currentFilter WRITE setCurrentFilter NOTIFY currentFilterChanged)
    // The current filter's patterns, for the file models' nameFilters.
    Q_PROPERTY(QStringList patterns READ patterns NOTIFY currentFilterChanged)

public:
    [[nodiscard]] bool active() const { return !m_mode.isEmpty(); }
    [[nodiscard]] QString mode() const { return m_mode; }
    [[nodiscard]] bool multiple() const { return m_multiple; }
    [[nodiscard]] QString title() const { return m_title; }
    [[nodiscard]] QString acceptLabel() const { return m_acceptLabel; }
    [[nodiscard]] QString suggestedName() const { return m_suggestedName; }
    [[nodiscard]] QVariantList filters() const { return m_filters; }
    [[nodiscard]] int currentFilter() const { return m_currentFilter; }
    void setCurrentFilter(int index);
    [[nodiscard]] QStringList patterns() const;

    // Prints paths as file:// URIs and quits with 0.
    Q_INVOKABLE void accept(const QStringList& paths);
    // Quits with 1, printing nothing.
    Q_INVOKABLE void cancel();

    Q_INVOKABLE bool isDir(const QString& path) const;
    Q_INVOKABLE bool exists(const QString& path) const;

Q_SIGNALS:
    void currentFilterChanged();

private:
    Picker();

    QString m_mode;
    bool m_multiple = false;
    QString m_title;
    QString m_acceptLabel;
    QString m_suggestedName;
    QVariantList m_filters;
    int m_currentFilter = 0;
    bool m_done = false;
};

} // namespace atlas
