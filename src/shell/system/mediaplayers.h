// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Play and pause, seeking and skipping for whichever app is playing, through
// MPRIS (https://specifications.freedesktop.org/mpris-spec/latest/). It looks
// when asked to: nothing runs while the menu is closed. With one app at a time,
// that's the app in front, or the one left running behind the home screen.
class MediaPlayers : public QObject {
    Q_OBJECT
    QML_ELEMENT
    // There's a player that can be played or paused.
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    // What the player says it can do.
    Q_PROPERTY(bool canSeek READ canSeek NOTIFY changed)
    Q_PROPERTY(bool canGoNext READ canGoNext NOTIFY changed)
    Q_PROPERTY(bool canGoPrevious READ canGoPrevious NOTIFY changed)

public:
    explicit MediaPlayers(QObject *parent = nullptr);
    MediaPlayers(const QDBusConnection &bus, QObject *parent);

    [[nodiscard]] bool available() const
    {
        return !m_player.isEmpty();
    }
    [[nodiscard]] bool playing() const
    {
        return m_playing;
    }
    [[nodiscard]] bool canSeek() const
    {
        return m_canSeek;
    }
    [[nodiscard]] bool canGoNext() const
    {
        return m_canGoNext;
    }
    [[nodiscard]] bool canGoPrevious() const
    {
        return m_canGoPrevious;
    }

    Q_INVOKABLE void look();
    Q_INVOKABLE void playPause();
    // Back (negative) or forward.
    Q_INVOKABLE void seek(int seconds);
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();

Q_SIGNALS:
    void changed();

private:
    void ask(const QString &player);
    void use(const QString &player, const QVariantMap &properties);
    void send(const QString &method, const QVariantList &arguments = { });

    QDBusConnection m_bus;
    QString m_player;
    bool m_playing = false;
    bool m_canSeek = false;
    bool m_canGoNext = false;
    bool m_canGoPrevious = false;
};
