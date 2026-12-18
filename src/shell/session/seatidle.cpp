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
        : QWaylandClientExtensionTemplate<IdleNotifier>(2)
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
    if (qGuiApp && QGuiApplication::platformName().startsWith(QLatin1String("wayland"))) {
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
    // m_notifier is there only with a QGuiApplication.
    const auto *wayland
        = m_notifier ? qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>() : nullptr;
    if (timeout.count() > 0 && m_notifier && m_notifier->isActive() && wayland && wayland->seat()) {
        const auto ms = uint32_t(timeout.count());
        struct ::ext_idle_notification_v1 *notification = nullptr;
#ifdef EXT_IDLE_NOTIFIER_V1_GET_INPUT_IDLE_NOTIFICATION_SINCE_VERSION
        if (!m_obeysApps
            && m_notifier->QWaylandClientExtension::version()
                >= EXT_IDLE_NOTIFIER_V1_GET_INPUT_IDLE_NOTIFICATION_SINCE_VERSION) {
            notification = m_notifier->get_input_idle_notification(ms, wayland->seat());
        }
#endif
        if (!notification) {
            notification = m_notifier->get_idle_notification(ms, wayland->seat());
        }
        m_notification = std::make_unique<IdleNotification>(notification, this);
    }
}
