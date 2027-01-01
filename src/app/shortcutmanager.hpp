#pragma once

// The shortcut registry: every bindable action with its defaults, plus the
// user's overrides, stored in shortcuts/bindings.

#include "util/singleton.hpp"

#include <QMap>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class ShortcutManager : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(ShortcutManager)

    Q_PROPERTY(QVariantMap bindings READ bindings NOTIFY shortcutsChanged)
    Q_PROPERTY(QVariantList shortcuts READ shortcuts NOTIFY shortcutsChanged)
    Q_PROPERTY(bool recording READ recording WRITE setRecording NOTIFY recordingChanged)
    // Set while something that needs every key, such as the embedded
    // terminal, has focus: app shortcuts stand aside for it.
    Q_PROPERTY(bool suspended READ suspended WRITE setSuspended NOTIFY suspendedChanged)

public:
    [[nodiscard]] QVariantMap bindings() const;
    [[nodiscard]] QVariantList shortcuts() const;
    [[nodiscard]] bool recording() const { return m_recording; }
    void setRecording(bool recording);
    [[nodiscard]] bool suspended() const { return m_suspended; }
    void setSuspended(bool suspended);

    Q_INVOKABLE QStringList sequencesFor(const QString& id) const;
    Q_INVOKABLE bool hasOverride(const QString& id) const;
    Q_INVOKABLE bool setSequences(const QString& id, const QStringList& seqs);
    Q_INVOKABLE bool addSequence(const QString& id, const QString& seq);
    Q_INVOKABLE bool removeSequence(const QString& id, const QString& seq);
    Q_INVOKABLE void resetAction(const QString& id);
    Q_INVOKABLE void resetAll();
    Q_INVOKABLE QVariantList conflicts(const QString& id, const QStringList& seqs) const;
    Q_INVOKABLE bool reassign(const QString& id, const QString& seq);
    Q_INVOKABLE QString sequenceFromKey(int key, int modifiers) const;
    Q_INVOKABLE bool isAcceptable(const QString& seq) const;
    Q_INVOKABLE bool isBareKey(const QString& seq) const;

Q_SIGNALS:
    void shortcutsChanged();
    void recordingChanged();
    void suspendedChanged();

private:
    ShortcutManager();
    [[nodiscard]] QStringList effective(const QString& id) const;
    void applyOverride(const QString& id, const QStringList& seqs);
    void persist() const;

    QMap<QString, QStringList> m_overrides;
    bool m_recording = false;
    bool m_suspended = false;
};

} // namespace atlas
