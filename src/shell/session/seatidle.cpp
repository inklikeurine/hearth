// SPDX-License-Identifier: GPL-3.0-or-later
#include "seatidle.h"

#include "qwayland-ext-idle-notify-v1.h"

#include <QGuiApplication>
#include <QtGui/qguiapplication_platform.h>
#include <QtWaylandClient/QWaylandClientExtensionTemplate>

class IdleNotifier : public QWaylandClientExtensionTemplate<IdleNotifier>,
                     public QtWayland::ext_idle_notifier_v1 {
public:
    IdleNotifier()
        : QWaylandClientExtensionTemplate<IdleNotifier>(1)
    {
        initialize();
    }
};

class IdleNotification : public QtWayland::ext_idle_notification_v1 {
public:
    IdleNotification(struct ::ext_idle_notification_v1 *notification, SeatIdle *seat)
        : QtWayland::ext_idle_notification_v1(notification)
        , m_seat(seat)
    {
    }
    ~IdleNotification() override
    {
        destroy();
    }
    Q_DISABLE_COPY_MOVE(IdleNotification)

protected:
    void ext_idle_notification_v1_idled() override
    {
        Q_EMIT m_seat->idled();
    }
    void ext_idle_notification_v1_resumed() override
    {
        Q_EMIT m_seat->resumed();
    }

private:
    SeatIdle *m_seat;
};

SeatIdle::SeatIdle(QObject *parent)
    : QObject(parent)
{
    if (QGuiApplication::platformName().startsWith(QLatin1String("wayland"))) {
        m_notifier = std::make_unique<IdleNotifier>();
        // labwc may announce it after this is made.
        connect(m_notifier.get(), &QWaylandClientExtension::activeChanged, this,
            [this] { watch(m_timeout); });
    }
}

SeatIdle::~SeatIdle() = default;

void SeatIdle::watch(std::chrono::milliseconds timeout)
{
    m_timeout = timeout;
    m_notification.reset();
    const auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (timeout.count() > 0 && m_notifier && m_notifier->isActive() && wayland && wayland->seat()) {
        m_notification = std::make_unique<IdleNotification>(
            m_notifier->get_idle_notification(uint32_t(timeout.count()), wayland->seat()), this);
    }
}
