// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QProcess>
#include <QtQml/qqmlregistration.h>

// The recovery menu and safe mode as the shell sees them. The image's helper
// (/usr/lib/hearth/recovery) decides at boot whether this start shows the
// recovery menu or runs in safe mode, and carries out the menu's choices as
// root: the menu starts them as hearth-recovery@CHOICE.service.
class Recovery : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // Why this start shows the recovery menu; empty when it doesn't.
    Q_PROPERTY(QString reason READ reason CONSTANT)
    // After three starts in a row that never reached the home screen, not
    // chosen at the boot menu.
    Q_PROPERTY(bool afterFailedStarts READ afterFailedStarts CONSTANT)
    // This start runs in safe mode.
    Q_PROPERTY(bool safeMode READ safeMode CONSTANT)
    // The version "previous" goes back to; empty when there's none.
    Q_PROPERTY(QString previousVersion READ previousVersion CONSTANT)
    // A choice is running.
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit Recovery(QObject *parent = nullptr);
    // ROOT is where /run is, SETTINGS the folder "Reset settings" empties and
    // SYSTEMCTL the program that starts the choices; for tests.
    Recovery(const QString &root, const QString &settings, const QString &systemctl,
        QObject *parent = nullptr);

    [[nodiscard]] QString reason() const
    {
        return m_reason;
    }
    [[nodiscard]] bool afterFailedStarts() const;
    [[nodiscard]] bool safeMode() const;
    [[nodiscard]] QString previousVersion() const;
    [[nodiscard]] bool busy() const
    {
        return m_process.state() != QProcess::NotRunning;
    }

    // Tells the system the menu showed, so the count of failed starts begins again.
    Q_INVOKABLE void reportShown() const;
    // previous, safe-mode, factory-reset or diagnostics: done() or failed().
    Q_INVOKABLE void choose(const QString &choice);
    // Hearth's own settings go back to how they started; apps and their data stay.
    Q_INVOKABLE bool resetSettings() const;

Q_SIGNALS:
    void busyChanged();
    // DETAIL: for diagnostics, the folder on the stick.
    void done(const QString &choice, const QString &detail);
    // REASON: for diagnostics, no-stick or write-failed; otherwise for the log.
    void failed(const QString &choice, const QString &reason);

private:
    void finished(int exitCode, QProcess::ExitStatus status);

    QString m_root;
    QString m_settings;
    QString m_systemctl;
    QString m_reason;
    QString m_choice;
    QProcess m_process;
};
