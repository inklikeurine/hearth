// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

// The install page's link to systemd-sysinstall, through its Varlink API
// (io.systemd.SysInstall; https://varlink.org/): the drives Hearth could go
// on, and the install itself with its progress. Only the installer boot may
// use it without a password (/usr/share/hearth/installer).
class Installer : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // Each drive: node (/dev/…), name, size (as text), fits, minimum (as text).
    Q_PROPERTY(QVariantList drives READ drives NOTIFY drivesChanged)
    // Of the whole install, 0 to 100.
    Q_PROPERTY(int progress READ progress NOTIFY progressChanged)
    // Where sysinstall listens; for tests.
    Q_PROPERTY(QString socketPath MEMBER m_socketPath)
    // The folder the stick's boot partition is mounted under; for tests.
    Q_PROPERTY(QString root MEMBER m_root)

public:
    explicit Installer(QObject *parent = nullptr);

    // Whether the box started from the USB stick to install, from what
    // /proc/cmdline holds: the kernel's options, with a line end after the last.
    [[nodiscard]] static bool startedToInstall(const QByteArray &cmdline);

    [[nodiscard]] QVariantList drives() const
    {
        return m_drives;
    }
    [[nodiscard]] int progress() const
    {
        return m_progress;
    }

    Q_INVOKABLE void listDrives();
    // Erases NODE and installs Hearth on it.
    Q_INVOKABLE void install(const QString &node);

Q_SIGNALS:
    void drivesChanged();
    void listed();
    void progressChanged();
    void installed();
    void failed(const QString &reason);

private:
    using Reply = std::function<void(const QJsonObject &)>;
    // Calls METHOD and passes each reply to ON_REPLY; DONE when the last came.
    void call(const QString &method, const QJsonObject &parameters, const Reply &onReply,
        const std::function<void()> &done);
    void setProgress(int progress);
    [[nodiscard]] QString bootFile() const;

    QString m_socketPath;
    QString m_root = QStringLiteral("/");
    QVariantList m_drives;
    int m_progress = 0;
    QLocalSocket *m_socket = nullptr;
};
