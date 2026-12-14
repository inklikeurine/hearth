// SPDX-License-Identifier: GPL-3.0-or-later
#include "updates.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

#include <chrono>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {

constexpr auto checkEvery = 30min;
constexpr auto tellAfter = 3h;
constexpr auto failingCheckEvery = 6h;
constexpr auto failingTellAfter = std::chrono::days(7);

QString firstLine(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return { };
    }
    return QString::fromUtf8(file.readLine()).trimmed();
}

} // namespace

Updates::Updates(QObject *parent)
    : Updates(u"/"_s,
          QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + u"/hearth"_s,
          parent)
{
}

Updates::Updates(const QString &root, const QString &state, QObject *parent)
    : QObject(parent)
    , m_root(QDir(root).absolutePath())
    , m_seenFile(state + u"/rollback-seen"_s)
    , m_failingToldFile(state + u"/failing-told"_s)
{
    // Missing outside Hearth's own image: then nothing ever happens.
    m_watcher.addPath(m_root + u"/run/hearth"_s);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &Updates::read);
    m_check.setInterval(checkEvery);
    connect(&m_check, &QTimer::timeout, this, [this] { checkAt(QDateTime::currentDateTime()); });
    // Checked too the moment an update is ready and the moment it goes quiet.
    connect(this, &Updates::readyChanged, this, [this] { checkAt(QDateTime::currentDateTime()); });
    connect(this, &Updates::inputIdleChanged, this, [this] {
        if (m_inputIdle) {
            checkAt(QDateTime::currentDateTime());
        }
    });
    m_failingCheck.setInterval(failingCheckEvery);
    connect(&m_failingCheck, &QTimer::timeout, this,
        [this] { checkFailingAt(QDateTime::currentDateTime()); });
    m_failingCheck.start();
    // Once QML has connected.
    QTimer::singleShot(0, this, [this] { checkFailingAt(QDateTime::currentDateTime()); });
    read();
}

void Updates::read()
{
    const QString ready = firstLine(m_root + u"/run/hearth/update-ready"_s);
    if (ready != m_ready) {
        m_ready = ready;
        m_readySince = QDateTime::currentDateTime();
        m_toldWaiting = false;
        if (m_ready.isEmpty()) {
            m_check.stop();
        } else {
            m_check.start();
        }
        Q_EMIT readyChanged();
    }
    QString failed = firstLine(m_root + u"/var/lib/hearth/rolled-back"_s);
    if (failed == firstLine(m_seenFile)) {
        failed.clear();
    }
    if (failed != m_rolledBack) {
        m_rolledBack = std::move(failed);
        Q_EMIT rolledBackChanged();
    }
}

void Updates::reportHome() const
{
    // Only where the updater made the folder.
    if (QFile file(m_root + u"/run/hearth/home-shown"_s); QFileInfo(file).dir().exists()) {
        if (!file.open(QIODevice::WriteOnly)) {
            qWarning("couldn't tell the updater the home screen showed: %s",
                qPrintable(file.errorString()));
        }
    }
}

void Updates::markRollbackSeen()
{
    if (m_rolledBack.isEmpty()) {
        return;
    }
    QDir().mkpath(QFileInfo(m_seenFile).path());
    if (QFile file(m_seenFile); file.open(QIODevice::WriteOnly)) {
        file.write(m_rolledBack.toUtf8() + '\n');
    }
    m_rolledBack.clear();
    Q_EMIT rolledBackChanged();
}

void Updates::checkFailingAt(const QDateTime &now)
{
    // Seconds since 1970, from the updater.
    const QString since = firstLine(m_root + u"/var/lib/hearth/failing-since"_s);
    bool number = false;
    const qint64 seconds = since.toLongLong(&number);
    if (!number || since == firstLine(m_failingToldFile)
        || QDateTime::fromSecsSinceEpoch(seconds).addDuration(failingTellAfter) > now) {
        return;
    }
    QDir().mkpath(QFileInfo(m_failingToldFile).path());
    if (QFile file(m_failingToldFile); file.open(QIODevice::WriteOnly)) {
        file.write(since.toUtf8() + '\n');
    }
    Q_EMIT checksFailingLong();
}

bool Updates::audioPlaying() const
{
    // Each sound card's playback devices: "state: RUNNING" only while sound
    // goes out. PipeWire suspends a device a few seconds after its last stream
    // stops or pauses.
    QDirIterator cards(m_root + u"/proc/asound"_s, { u"card*"_s }, QDir::Dirs);
    while (cards.hasNext()) {
        QDirIterator devices(cards.next(), { u"pcm*p"_s }, QDir::Dirs);
        while (devices.hasNext()) {
            QDirIterator subs(devices.next(), { u"sub*"_s }, QDir::Dirs);
            while (subs.hasNext()) {
                if (firstLine(subs.next() + u"/status"_s) == "state: RUNNING"_L1) {
                    return true;
                }
            }
        }
    }
    return false;
}

void Updates::checkAt(const QDateTime &now)
{
    if (m_ready.isEmpty()) {
        return;
    }
    if (m_inputIdle && !audioPlaying()) {
        Q_EMIT restartNow();
        return;
    }
    if (!m_toldWaiting
        && m_readySince.msecsTo(now) >= std::chrono::milliseconds(tellAfter).count()) {
        m_toldWaiting = true;
        Q_EMIT waitingLong();
    }
}
