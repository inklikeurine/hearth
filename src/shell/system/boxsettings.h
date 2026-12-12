// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDateTime>
#include <QObject>
#include <QProcess>
#include <QtQml/qqmlregistration.h>

// The Updates, Reset and Developer mode pages as the shell sees them. The
// image's settings helper (/usr/lib/hearth/settings) makes each change as root:
// the page starts it as hearth-settings@CHANGE.service, which only the
// hearth-admin group may do. What the helper keeps is read back from
// /var/lib/hearth and /run/hearth.
class BoxSettings : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // The running version.
    Q_PROPERTY(QString version READ version CONSTANT)
    // The version "go-back" goes back to; empty when there's none.
    Q_PROPERTY(QString previousVersion READ previousVersion NOTIFY changed)
    // Updates are paused until then; invalid when they aren't.
    Q_PROPERTY(QDateTime pausedUntil READ pausedUntil NOTIFY changed)
    // Updates are off until they're turned back on.
    Q_PROPERTY(bool updatesOff READ updatesOff NOTIFY changed)
    // Where updates come from; empty for Hearth's own server.
    Q_PROPERTY(QString updateServer READ updateServer NOTIFY changed)
    // When the updater last looked for a new version.
    Q_PROPERTY(QDateTime lastCheck READ lastCheck NOTIFY changed)
    Q_PROPERTY(bool ssh READ ssh NOTIFY changed)
    // The SSH keys let in, each as "comment fingerprint".
    Q_PROPERTY(QStringList sshKeys READ sshKeys NOTIFY changed)
    // The keys ssh-keys-find found on a stick, not added yet.
    Q_PROPERTY(QStringList foundKeys READ foundKeys NOTIFY changed)
    // Why ssh-keys-find found none: no-stick or none.
    Q_PROPERTY(QString keySearch READ keySearch NOTIFY changed)
    Q_PROPERTY(bool moreLogs READ moreLogs NOTIFY changed)
    // The box's name on the network, as in name.local, for logging in with SSH.
    Q_PROPERTY(QString boxName READ boxName NOTIFY changed)
    // A change is running.
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit BoxSettings(QObject *parent = nullptr);
    // ROOT is where /usr, /run and /var are, SYSTEMCTL the program that starts
    // the changes; for tests.
    BoxSettings(const QString &root, const QString &systemctl, QObject *parent = nullptr);

    [[nodiscard]] QString version() const;
    [[nodiscard]] QString previousVersion() const;
    [[nodiscard]] QDateTime pausedUntil() const;
    [[nodiscard]] bool updatesOff() const;
    [[nodiscard]] QString updateServer() const;
    [[nodiscard]] QDateTime lastCheck() const;
    [[nodiscard]] bool ssh() const;
    [[nodiscard]] QStringList sshKeys() const;
    [[nodiscard]] QStringList foundKeys() const;
    [[nodiscard]] QString keySearch() const;
    [[nodiscard]] bool moreLogs() const;
    [[nodiscard]] QString boxName() const;
    [[nodiscard]] bool busy() const
    {
        return m_process.state() != QProcess::NotRunning;
    }

    // One of the helper's changes, such as updates-off: done() or failed().
    Q_INVOKABLE void change(const QString &what);
    // Updates from ADDRESS; empty for Hearth's own server.
    Q_INVOKABLE void setUpdateServer(const QString &address);
    // Looks for a new version now.
    Q_INVOKABLE void checkNow();

Q_SIGNALS:
    void changed();
    void busyChanged();
    void done(const QString &what);
    // REASON is for the log.
    void failed(const QString &what, const QString &reason);

private:
    void start(const QString &what, const QString &unit);
    [[nodiscard]] QString read(const QString &path) const;

    QString m_root;
    QString m_systemctl;
    QString m_what;
    QProcess m_process;
};
