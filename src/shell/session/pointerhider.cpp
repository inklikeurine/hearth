// SPDX-License-Identifier: GPL-3.0-or-later
#include "pointerhider.h"

#include <chrono>
#include <cstdlib>

using namespace std::chrono_literals;

namespace {

// labwc's timer and the trip from here to the keyboard take a few
// milliseconds. The mouse moving in this short time after a hide goes unseen
// until the next use.
constexpr qint64 echoSlackMs = 150;

} // namespace

PointerHider::PointerHider(QObject *parent)
    : QObject(parent)
{
    m_seat.setObeysApps(false);
    connect(&m_seat, &SeatIdle::idled, this, &PointerHider::idled);
    restart();
}

void PointerHider::setCommandServer(CommandServer *server)
{
    if (server == m_server) {
        return;
    }
    if (m_server) {
        m_server->disconnect(this);
    }
    m_server = server;
    if (m_server) {
        connect(m_server, &CommandServer::keyboardConnected, this, [this] {
            if (m_running) {
                hide();
            }
        });
    }
    Q_EMIT commandServerChanged();
}

void PointerHider::setRunning(bool running)
{
    if (running != m_running) {
        m_running = running;
        Q_EMIT runningChanged();
        restart();
    }
}

void PointerHider::setSeconds(int seconds)
{
    if (seconds != m_seconds) {
        m_seconds = seconds;
        Q_EMIT secondsChanged();
        restart();
    }
}

bool PointerHider::isOwnEcho(qint64 ms, int seconds)
{
    return std::abs(ms - qint64(seconds) * 1000) < echoSlackMs;
}

void PointerHider::restart()
{
    m_lastHide.invalidate();
    m_seat.watch(m_running && m_seconds > 0 ? std::chrono::seconds(m_seconds) : 0ms);
}

void PointerHider::idled()
{
    // Nothing came after the last hide but its own key.
    if (m_lastHide.isValid() && isOwnEcho(m_lastHide.elapsed(), m_seconds)) {
        return;
    }
    hide();
}

void PointerHider::hide()
{
    if (m_server && m_server->hidePointer()) {
        m_lastHide.start();
        ++m_hides;
        Q_EMIT hidesChanged();
    }
}
