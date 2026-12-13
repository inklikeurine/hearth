// SPDX-License-Identifier: GPL-3.0-or-later
#include "mediaplayers.h"

#include "buses.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QRegularExpression>
#include <QVariantMap>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

constexpr auto path = "/org/mpris/MediaPlayer2"_L1;
constexpr auto interface = "org.mpris.MediaPlayer2.Player"_L1;
// A player that doesn't answer mustn't hold the menu up.
constexpr int waitMs = 1000;
constexpr qsizetype mostPlayers = 20;

} // namespace

MediaPlayers::MediaPlayers(QObject *parent)
    : MediaPlayers(Buses::session(), parent)
{
}

MediaPlayers::MediaPlayers(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
}

void MediaPlayers::look()
{
    if (!m_player.isEmpty()) {
        m_player.clear();
        m_playing = false;
        m_canSeek = false;
        m_canGoNext = false;
        m_canGoPrevious = false;
        Q_EMIT changed();
    }
    if (!m_bus.isConnected()) {
        return;
    }
    const QDBusMessage call = QDBusMessage::createMethodCall(u"org.freedesktop.DBus"_s,
        u"/org/freedesktop/DBus"_s, u"org.freedesktop.DBus"_s, u"ListNames"_s);
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call, waitMs), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        const QDBusPendingReply<QStringList> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            return;
        }
        const QStringList players
            = reply.value().filter(QRegularExpression(u"^org\\.mpris\\.MediaPlayer2\\."_s));
        for (const auto shown = players.first(std::min(players.size(), mostPlayers));
            const QString &player : shown) {
            ask(player);
        }
    });
}

void MediaPlayers::ask(const QString &player)
{
    QDBusMessage call = QDBusMessage::createMethodCall(
        player, path, u"org.freedesktop.DBus.Properties"_s, u"GetAll"_s);
    call << QString(interface);
    // Owned by this, and deleted when the answer comes; the checker can't follow it.
    // NOLINTBEGIN(clang-analyzer-cplusplus.NewDeleteLeaks)
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call, waitMs), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, player] {
        const QDBusPendingReply<QVariantMap> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            return;
        }
        const QString status = reply.value().value(u"PlaybackStatus"_s).toString();
        if (status == "Playing"_L1 || status == "Paused"_L1) {
            use(player, reply.value());
        }
    });
}
// NOLINTEND(clang-analyzer-cplusplus.NewDeleteLeaks)

void MediaPlayers::use(const QString &player, const QVariantMap &properties)
{
    const bool playing = properties.value(u"PlaybackStatus"_s).toString() == "Playing"_L1;
    // The one that's playing wins over ones that are paused.
    if (m_player.isEmpty() || (playing && !m_playing)) {
        m_player = player;
        m_playing = playing;
        // A player that doesn't say it can, can't.
        m_canSeek = properties.value(u"CanSeek"_s).toBool();
        m_canGoNext = properties.value(u"CanGoNext"_s).toBool();
        m_canGoPrevious = properties.value(u"CanGoPrevious"_s).toBool();
        Q_EMIT changed();
    }
}

void MediaPlayers::send(const QString &method, const QVariantList &arguments)
{
    if (m_player.isEmpty() || !m_bus.isConnected()) {
        return;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(m_player, path, interface, method);
    call.setArguments(arguments);
    m_bus.call(call, QDBus::NoBlock);
}

void MediaPlayers::playPause()
{
    if (m_player.isEmpty()) {
        return;
    }
    send(u"PlayPause"_s);
    // What it's asked for; the next look says what happened.
    m_playing = !m_playing;
    Q_EMIT changed();
}

void MediaPlayers::seek(int seconds)
{
    if (m_canSeek) {
        // MPRIS counts in microseconds.
        send(u"Seek"_s, { qlonglong(seconds) * 1'000'000 });
    }
}

void MediaPlayers::next()
{
    if (m_canGoNext) {
        send(u"Next"_s);
    }
}

void MediaPlayers::previous()
{
    if (m_canGoPrevious) {
        send(u"Previous"_s);
    }
}
