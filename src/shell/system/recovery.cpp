// SPDX-License-Identifier: GPL-3.0-or-later
#include "recovery.h"

#include <QDir>
#include <QFile>

using namespace Qt::StringLiterals;

namespace {

QString firstLine(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return { };
    }
    return QString::fromUtf8(file.readLine()).trimmed();
}

} // namespace

// Not QStandardPaths: the menu and safe mode read settings from an empty folder
// (hearth-session), and it's the real one that's reset.
Recovery::Recovery(QObject *parent)
    : Recovery(u"/"_s, QDir::homePath() + u"/.config/hearth"_s, u"systemctl"_s, parent)
{
}

Recovery::Recovery(
    const QString &root, const QString &settings, const QString &systemctl, QObject *parent)
    : QObject(parent)
    , m_root(QDir(root).absolutePath())
    , m_settings(settings)
    , m_systemctl(systemctl)
    , m_reason(firstLine(m_root + u"/run/hearth-recovery"_s))
{
    connect(&m_process, &QProcess::stateChanged, this, &Recovery::busyChanged);
    connect(&m_process, &QProcess::finished, this, &Recovery::finished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            Q_EMIT failed(m_choice, m_process.errorString());
        }
    });
}

bool Recovery::afterFailedStarts() const
{
    // The helper's reason: "N starts in a row didn't reach the home screen".
    return !m_reason.isEmpty() && m_reason.front().isDigit();
}

bool Recovery::safeMode() const
{
    return QFile::exists(m_root + u"/run/hearth/safe-mode"_s);
}

QString Recovery::previousVersion() const
{
    return firstLine(m_root + u"/run/hearth/previous-version"_s);
}

void Recovery::reportShown() const
{
    QFile file(m_root + u"/run/hearth/recovery-shown"_s);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning("recovery: couldn't say the menu showed: %s", qPrintable(file.errorString()));
    }
}

void Recovery::choose(const QString &choice)
{
    static const QStringList choices
        = { u"previous"_s, u"safe-mode"_s, u"factory-reset"_s, u"diagnostics"_s };
    if (busy()) {
        return;
    }
    if (!choices.contains(choice)) {
        Q_EMIT failed(choice, u"not a recovery choice"_s);
        return;
    }
    m_choice = choice;
    QFile::remove(m_root + u"/run/hearth/diagnostics"_s);
    m_process.start(m_systemctl, { u"start"_s, u"hearth-recovery@%1.service"_s.arg(choice) });
}

void Recovery::finished(int exitCode, QProcess::ExitStatus status)
{
    const QString news = firstLine(m_root + u"/run/hearth/diagnostics"_s);
    if (status == QProcess::NormalExit && exitCode == 0) {
        Q_EMIT done(m_choice, m_choice == u"diagnostics"_s ? news : QString());
        return;
    }
    QString reason = news;
    if (m_choice != u"diagnostics"_s || reason.isEmpty()) {
        reason = QString::fromUtf8(m_process.readAllStandardError()).trimmed();
    }
    Q_EMIT failed(m_choice, reason);
}

bool Recovery::resetSettings() const
{
    QDir settings(m_settings);
    return !settings.exists() || settings.removeRecursively();
}
