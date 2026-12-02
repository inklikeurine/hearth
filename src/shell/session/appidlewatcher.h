// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "seatidle.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Says when nobody has pressed anything for a while while an app is in front,
// as labwc sees it. An app that asks for the screen to stay on, as video players
// do, holds it off. Unlike IdleWatcher, pointer movement counts as a press: the
// shell can't see the app's input, only labwc's word for it.
class AppIdleWatcher : public QObject {
    Q_OBJECT
    QML_ELEMENT
    // In seconds; 0 is never.
    Q_PROPERTY(int seconds READ seconds WRITE setSeconds NOTIFY secondsChanged)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    Q_PROPERTY(bool idle READ idle NOTIFY idleChanged)

public:
    explicit AppIdleWatcher(QObject *parent = nullptr);

    [[nodiscard]] int seconds() const
    {
        return m_seconds;
    }
    void setSeconds(int seconds);
    [[nodiscard]] bool running() const
    {
        return m_running;
    }
    void setRunning(bool running);
    [[nodiscard]] bool idle() const
    {
        return m_idle;
    }
    // QUICK: two seconds, whatever "seconds" says, for the session test, which
    // can't wait minutes. Dev sessions only.
    Q_INVOKABLE void setQuick(bool quick);

Q_SIGNALS:
    void secondsChanged();
    void runningChanged();
    void idleChanged();

private:
    void restart();
    void setIdle(bool idle);

    SeatIdle m_seat;
    int m_seconds = 0;
    bool m_running = true;
    bool m_quick = false;
    bool m_idle = false;
};
