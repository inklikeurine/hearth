// SPDX-License-Identifier: GPL-3.0-or-later
#include "networkstate.h"

#include "buses.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

using namespace Qt::StringLiterals;

namespace {

constexpr auto service = "org.freedesktop.NetworkManager"_L1;
constexpr auto path = "/org/freedesktop/NetworkManager"_L1;
constexpr auto properties = "org.freedesktop.DBus.Properties"_L1;
// NMState: connected to a network; to the internet beyond it too, as far as
// the connectivity check knows. In between: no internet, or a Wi-Fi login page.
constexpr uint connectedLocal = 50;
constexpr uint connectedGlobal = 70;

} // namespace

NetworkState::NetworkState(QObject *parent)
    : NetworkState(Buses::system(), parent)
{
}

NetworkState::NetworkState(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    if (!m_bus.isConnected()) {
        return;
    }
    const QString sender = m_bus.interface() ? QString(service) : QString();
    m_bus.connect(sender, path, properties, u"PropertiesChanged"_s, this,
        SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
    ask();
}

void NetworkState::ask()
{
    QDBusMessage call = QDBusMessage::createMethodCall(service, path, properties, u"GetAll"_s);
    call << QString(service);
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        const QDBusPendingReply<QVariantMap> reply = *watcher;
        if (!reply.isError()) {
            use(reply.value());
        }
        watcher->deleteLater();
    });
}

void NetworkState::propertiesChanged(
    const QString &interface, const QVariantMap &changed, const QStringList &)
{
    if (interface == service) {
        use(changed);
    }
}

void NetworkState::use(const QVariantMap &properties)
{
    m_state = properties.value(u"State"_s, m_state).toUInt();
    m_type = properties.value(u"PrimaryConnectionType"_s, m_type).toString();
    Kind kind = None;
    if (m_state >= connectedLocal) {
        kind = m_type == "802-11-wireless"_L1 ? Wifi : Wired;
    }
    const bool internet = m_state < connectedLocal || m_state >= connectedGlobal;
    if (kind != m_kind || internet != m_internet) {
        m_kind = kind;
        m_internet = internet;
        Q_EMIT changed();
    }
}
