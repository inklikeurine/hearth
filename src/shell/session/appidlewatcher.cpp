// SPDX-License-Identifier: GPL-3.0-or-later
#include "appidlewatcher.h"

using namespace std::chrono_literals;
using namespace Qt::StringLiterals;

AppIdleWatcher::AppIdleWatcher(QObject *parent)
    : QObject(parent)
{
    connect(&m_seat, &SeatIdle::idled, this, [this] { setIdle(true); });
    connect(&m_seat, &SeatIdle::resumed, this, [this] { setIdle(false); });
}

void AppIdleWatcher::setSeconds(int seconds)
{
    if (seconds != m_seconds) {
        m_seconds = seconds;
        Q_EMIT secondsChanged();
        restart();
    }
}

void AppIdleWatcher::setRunning(bool running)
{
    if (running != m_running) {
        m_running = running;
        Q_EMIT runningChanged();
        restart();
    }
}

void AppIdleWatcher::setQuick(bool quick)
{
    if (qEnvironmentVariable("HEARTH_SESSION_DEV") == "1"_L1) {
        m_quick = quick;
        restart();
    }
}

void AppIdleWatcher::restart()
{
    setIdle(false);
    const std::chrono::milliseconds timeout = m_quick ? 2s : std::chrono::seconds(m_seconds);
    m_seat.watch(m_running && m_seconds > 0 ? timeout : 0ms);
}

void AppIdleWatcher::setIdle(bool idle)
{
    if (idle != m_idle) {
        m_idle = idle;
        Q_EMIT idleChanged();
    }
}
