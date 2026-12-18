// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "commandserver.h"
#include "seatidle.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

// Hides the mouse pointer when nobody has used any input for a few seconds, and
// when the on-screen keyboard connects. An air-mouse remote has a mouse in it,
// so labwc shows a pointer that would otherwise sit on the screen all the time.
// labwc can only hide the pointer from a key binding, so the on-screen keyboard
// presses the bound key (src/session/labwc/rc.xml); the pointer shows again when
// the mouse moves. An app asking for the screen to stay on doesn't hold this
// off, where labwc allows it.
//
// That key counts as input to labwc too. So each hide puts off the screensaver
// and the quiet time for updates by these few seconds, once each time someone
// uses the box; and labwc says "idle" again one wait after it, which isn't for
// this.
class PointerHider : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(CommandServer *commandServer READ commandServer WRITE setCommandServer NOTIFY
            commandServerChanged)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    Q_PROPERTY(int seconds READ seconds WRITE setSeconds NOTIFY secondsChanged)
    // How many times it has hidden the pointer, for the session test.
    Q_PROPERTY(int hides READ hides NOTIFY hidesChanged)

public:
    explicit PointerHider(QObject *parent = nullptr);

    [[nodiscard]] CommandServer *commandServer() const
    {
        return m_server;
    }
    void setCommandServer(CommandServer *server);
    [[nodiscard]] bool running() const
    {
        return m_running;
    }
    void setRunning(bool running);
    [[nodiscard]] int seconds() const
    {
        return m_seconds;
    }
    void setSeconds(int seconds);
    [[nodiscard]] int hides() const
    {
        return m_hides;
    }

    // Whether an "idle" that comes MS after the last hide came from that hide's
    // own key, with a wait of SECONDS.
    static bool isOwnEcho(qint64 ms, int seconds);

Q_SIGNALS:
    void commandServerChanged();
    void runningChanged();
    void secondsChanged();
    void hidesChanged();

private:
    void restart();
    void idled();
    void hide();

    SeatIdle m_seat;
    QPointer<CommandServer> m_server;
    QElapsedTimer m_lastHide;
    bool m_running = true;
    int m_seconds = 3;
    int m_hides = 0;
};
