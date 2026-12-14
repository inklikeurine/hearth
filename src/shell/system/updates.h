// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Updates as the shell sees them. The image's updater (/usr/lib/hearth/update)
// installs a new version into the other slot and says so in
// /run/hearth/update-ready; the shell restarts the box for it at a quiet moment,
// never during viewing. It also tells the updater the home screen showed, so the
// boot counts as good, says when a version failed to boot and the box went
// back to the one before, and when no check for updates has worked for a week.
class Updates : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // The version waiting for a restart, if any.
    Q_PROPERTY(QString ready READ ready NOTIFY readyChanged)
    // A version that failed to boot, until markRollbackSeen().
    Q_PROPERTY(QString rolledBack READ rolledBack NOTIFY rolledBackChanged)
    // Nobody has pressed anything for a while and no app holds the screen on.
    Q_PROPERTY(bool inputIdle MEMBER m_inputIdle NOTIFY inputIdleChanged)

public:
    explicit Updates(QObject *parent = nullptr);
    // ROOT is where /run, /var and /proc are, and STATE where the shell keeps
    // what it has told; for tests.
    Updates(const QString &root, const QString &state, QObject *parent = nullptr);

    [[nodiscard]] QString ready() const
    {
        return m_ready;
    }
    [[nodiscard]] QString rolledBack() const
    {
        return m_rolledBack;
    }

    // Tells the updater the home screen showed.
    Q_INVOKABLE void reportHome() const;
    Q_INVOKABLE void markRollbackSeen();
    // Sound is going out of any sound card.
    [[nodiscard]] bool audioPlaying() const;
    // Restarts now if it's quiet; says so once an update has waited three hours.
    // Done when an update is ready, when it goes quiet, and every 30 minutes.
    void checkAt(const QDateTime &now);
    // Says once when the updater's checks have failed for a week
    // (/var/lib/hearth/failing-since). Done at start and every six hours.
    void checkFailingAt(const QDateTime &now);

Q_SIGNALS:
    void readyChanged();
    void rolledBackChanged();
    void inputIdleChanged();
    void restartNow();
    void waitingLong();
    void checksFailingLong();

private:
    void read();

    QString m_root;
    QString m_seenFile;
    QString m_failingToldFile;
    QString m_ready;
    QString m_rolledBack;
    QDateTime m_readySince;
    bool m_inputIdle = false;
    bool m_toldWaiting = false;
    QFileSystemWatcher m_watcher;
    QTimer m_check;
    QTimer m_failingCheck;
};
