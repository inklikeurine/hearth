// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>

#include <chrono>
#include <memory>

class IdleNotifier;
class IdleNotification;

// Says when nobody has used any input for a while, as labwc sees it, through the
// idle protocol (ext-idle-notify). labwc holds it off while an app asks for the
// screen to stay on (idle-inhibit), as video players do. Pointer movement counts
// as use there. Nothing happens outside a Wayland session, or with no
// QGuiApplication.
class SeatIdle : public QObject {
    Q_OBJECT

public:
    explicit SeatIdle(QObject *parent = nullptr);
    ~SeatIdle() override;
    Q_DISABLE_COPY_MOVE(SeatIdle)

    // Watches for TIMEOUT with no input, from now; zero stops watching.
    void watch(std::chrono::milliseconds timeout);
    // Whether an app asking for the screen to stay on holds it off; it does
    // unless this is turned off. Off needs version 2 of the protocol, which
    // labwc may not offer. From the next watch().
    void setObeysApps(bool obeys)
    {
        m_obeysApps = obeys;
    }

Q_SIGNALS:
    void idled();
    void resumed();

private:
    std::unique_ptr<IdleNotifier> m_notifier;
    std::unique_ptr<IdleNotification> m_notification;
    std::chrono::milliseconds m_timeout { 0 };
    bool m_obeysApps = true;
};
