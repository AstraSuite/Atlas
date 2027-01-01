#pragma once

// Branch, branches and recent commits of the repository around currentPath,
// for the git modal and status bar, through the git command line.

#include "util/singleton.hpp"

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class GitManager : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(GitManager)

    Q_PROPERTY(QString currentPath READ currentPath WRITE setCurrentPath NOTIFY currentPathChanged)
    Q_PROPERTY(bool isGitRepo READ isGitRepo NOTIFY repoChanged)
    Q_PROPERTY(QString branchName READ branchName NOTIFY repoChanged)
    Q_PROPERTY(QStringList branches READ branches NOTIFY repoChanged)
    Q_PROPERTY(QVariantList commits READ commits NOTIFY repoChanged)
    Q_PROPERTY(bool isOperating READ isOperating NOTIFY operatingChanged)
    Q_PROPERTY(QString lastStatusMessage READ lastStatusMessage NOTIFY statusMessageChanged)

public:
    [[nodiscard]] QString currentPath() const { return m_currentPath; }
    void setCurrentPath(const QString& path);
    [[nodiscard]] bool isGitRepo() const { return m_isGitRepo; }
    [[nodiscard]] QString branchName() const { return m_branchName; }
    [[nodiscard]] QStringList branches() const { return m_branches; }
    [[nodiscard]] QVariantList commits() const { return m_commits; }
    [[nodiscard]] bool isOperating() const { return m_isOperating; }
    [[nodiscard]] QString lastStatusMessage() const { return m_lastStatusMessage; }

    Q_INVOKABLE void checkRepo();
    Q_INVOKABLE void switchBranch(const QString& branch);
    Q_INVOKABLE void pull();
    Q_INVOKABLE void fetch();

Q_SIGNALS:
    void currentPathChanged();
    void repoChanged();
    void operatingChanged();
    void statusMessageChanged();

private:
    GitManager() = default;
    void setStatus(bool operating, const QString& message);
    void runOperation(const QString& startMessage, const QStringList& args,
        std::function<QString(bool ok, const QString& out, const QString& err)> describe);

    QString m_currentPath;
    bool m_isGitRepo = false;
    QString m_branchName;
    QStringList m_branches;
    QVariantList m_commits;
    bool m_isOperating = false;
    QString m_lastStatusMessage;
    quint64 m_checkGeneration = 0;
};

} // namespace atlas
