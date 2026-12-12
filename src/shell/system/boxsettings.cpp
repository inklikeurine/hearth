// SPDX-License-Identifier: GPL-3.0-or-later
#include "boxsettings.h"
#include "buses.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace {

// The helper's changes (/usr/lib/hearth/settings), but update-server, which
// takes an address.
const QStringList &changes()
{
    static const QStringList all = {
        u"updates-pause-week"_s,
        u"updates-pause-month"_s,
        u"updates-off"_s,
        u"updates-on"_s,
        u"update-server-default"_s,
        u"go-back"_s,
        u"factory-reset"_s,
        u"ssh-on"_s,
        u"ssh-off"_s,
        u"ssh-keys-find"_s,
        u"ssh-keys-add"_s,
        u"ssh-keys-cancel"_s,
        u"ssh-keys-remove"_s,
        u"more-logs-on"_s,
        u"more-logs-off"_s,
    };
    return all;
}

// As systemd-escape writes a unit's instance: "/" becomes "-", and anything
// but letters, digits, ":", "_" and a "." that isn't first becomes \xNN.
QString escape(const QString &text)
{
    QString escaped;
    const QByteArray bytes = text.toUtf8();
    for (qsizetype i = 0; i < bytes.size(); ++i) {
        const char c = bytes.at(i);
        if (c == '/') {
            escaped += u'-';
        } else if (std::isalnum(static_cast<unsigned char>(c)) || c == ':' || c == '_'
            || (c == '.' && i > 0)) {
            escaped += QLatin1Char(c);
        } else {
            escaped += u"\\x%1"_s.arg(static_cast<unsigned char>(c), 2, 16, QLatin1Char('0'));
        }
    }
    return escaped;
}

// ssh-keygen -l's lines, "256 SHA256:… comment (ED25519)", as "comment SHA256:…".
QStringList keys(const QString &listing)
{
    static const QRegularExpression line(uR"(^\d+ (\S+) (.*) \(\S+\)$)"_s);
    QStringList found;
    const QStringList lines = listing.split(u'\n', Qt::SkipEmptyParts);
    for (const QString &each : lines) {
        const QRegularExpressionMatch match = line.match(each.trimmed());
        if (match.hasMatch()) {
            found << match.captured(2) + u' ' + match.captured(1);
        }
    }
    return found;
}

} // namespace

// In a test session there's no Hearth box to change, and systemctl would reach
// the developer's own computer.
BoxSettings::BoxSettings(QObject *parent)
    : BoxSettings(u"/"_s, Buses::isTestSession() ? QString() : u"systemctl"_s, parent)
{
}

BoxSettings::BoxSettings(const QString &root, const QString &systemctl, QObject *parent)
    : QObject(parent)
    , m_root(QDir(root).absolutePath())
    , m_systemctl(systemctl)
{
    connect(&m_process, &QProcess::stateChanged, this, &BoxSettings::busyChanged);
    connect(
        &m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
            Q_EMIT changed();
            if (status == QProcess::NormalExit && exitCode == 0) {
                Q_EMIT done(m_what);
            } else {
                Q_EMIT failed(
                    m_what, QString::fromUtf8(m_process.readAllStandardError()).trimmed());
            }
        });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            Q_EMIT failed(m_what, m_process.errorString());
        }
    });
}

QString BoxSettings::read(const QString &path) const
{
    QFile file(m_root + u'/' + path);
    if (!file.open(QIODevice::ReadOnly)) {
        return { };
    }
    return QString::fromUtf8(file.readAll()).trimmed();
}

QString BoxSettings::version() const
{
    static const QRegularExpression line(
        uR"(^IMAGE_VERSION=["']?([^"'\n]*))"_s, QRegularExpression::MultilineOption);
    return line.match(read(u"usr/lib/os-release"_s)).captured(1);
}

QString BoxSettings::previousVersion() const
{
    return read(u"run/hearth/previous-version"_s);
}

QDateTime BoxSettings::pausedUntil() const
{
    const QString pause = read(u"var/lib/hearth/update-pause"_s);
    if (!pause.startsWith(u"until "_s)) {
        return { };
    }
    const QDateTime until = QDateTime::fromSecsSinceEpoch(pause.mid(6).toLongLong());
    return until > QDateTime::currentDateTime() ? until : QDateTime();
}

bool BoxSettings::updatesOff() const
{
    return read(u"var/lib/hearth/update-pause"_s) == u"off"_s;
}

QString BoxSettings::updateServer() const
{
    return read(u"var/lib/hearth/update-server"_s);
}

QDateTime BoxSettings::lastCheck() const
{
    const QString seconds = read(u"var/lib/hearth/last-check"_s);
    return seconds.isEmpty() ? QDateTime() : QDateTime::fromSecsSinceEpoch(seconds.toLongLong());
}

bool BoxSettings::ssh() const
{
    return QFile::exists(m_root + u"/var/lib/hearth/developer-ssh"_s);
}

QStringList BoxSettings::sshKeys() const
{
    return keys(read(u"var/lib/hearth/ssh-keys.txt"_s));
}

QStringList BoxSettings::foundKeys() const
{
    return keys(read(u"run/hearth/ssh-keys-found.txt"_s));
}

QString BoxSettings::keySearch() const
{
    const QString found = read(u"run/hearth/ssh-keys-found.txt"_s);
    return found == u"none"_s || found == u"no-stick"_s ? found : QString();
}

bool BoxSettings::moreLogs() const
{
    return QFile::exists(m_root + u"/var/lib/hearth/more-logs"_s);
}

// hostnamed keeps the name there; until it's named, the box is called
// hearth (DEFAULT_HOSTNAME in os-release).
QString BoxSettings::boxName() const
{
    const QString name = read(u"etc/hostname"_s);
    return name.isEmpty() ? u"hearth"_s : name;
}

void BoxSettings::change(const QString &what)
{
    if (!changes().contains(what)) {
        Q_EMIT failed(what, u"not a settings change"_s);
        return;
    }
    start(what, u"hearth-settings@%1.service"_s.arg(what));
}

void BoxSettings::setUpdateServer(const QString &address)
{
    const QString trimmed = address.trimmed();
    if (trimmed.isEmpty()) {
        change(u"update-server-default"_s);
        return;
    }
    start(u"update-server"_s, u"hearth-settings-server@%1.service"_s.arg(escape(trimmed)));
}

void BoxSettings::checkNow()
{
    start(u"check-now"_s, u"hearth-update.service"_s);
}

void BoxSettings::start(const QString &what, const QString &unit)
{
    if (busy()) {
        return;
    }
    m_what = what;
    if (m_systemctl.isEmpty()) {
        Q_EMIT failed(what, u"not on a Hearth box"_s);
        return;
    }
    m_process.start(m_systemctl, { u"start"_s, unit });
}
