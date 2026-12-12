// SPDX-License-Identifier: GPL-3.0-or-later
#include "networksettings.h"

#include "buses.h"

#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QRegularExpression>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

// NetworkManager's settings for a connection: a{sa{sv}}.
using ConnectionSettings = QMap<QString, QVariantMap>;
Q_DECLARE_METATYPE(ConnectionSettings)

namespace {

constexpr auto nm = "org.freedesktop.NetworkManager"_L1;
constexpr auto nmPath = "/org/freedesktop/NetworkManager"_L1;
constexpr auto settingsPath = "/org/freedesktop/NetworkManager/Settings"_L1;
constexpr auto device = "org.freedesktop.NetworkManager.Device"_L1;
constexpr auto wireless = "org.freedesktop.NetworkManager.Device.Wireless"_L1;
constexpr auto accessPoint = "org.freedesktop.NetworkManager.AccessPoint"_L1;
constexpr auto connection = "org.freedesktop.NetworkManager.Settings.Connection"_L1;
constexpr auto properties = "org.freedesktop.DBus.Properties"_L1;
constexpr auto hostname = "org.freedesktop.hostname1"_L1;
constexpr auto hostnamePath = "/org/freedesktop/hostname1"_L1;
// NMDeviceType and NMDeviceState.
constexpr uint ethernet = 1;
constexpr uint wifiType = 2;
constexpr uint activated = 100;
constexpr uint deviceFailed = 120;

QDBusMessage method(const QString &path, const QString &interface, const QString &name,
    const QVariantList &arguments = { })
{
    QDBusMessage message = QDBusMessage::createMethodCall(nm, path, interface, name);
    message.setArguments(arguments);
    return message;
}

QList<QDBusObjectPath> paths(const QDBusMessage &reply)
{
    return qdbus_cast<QList<QDBusObjectPath>>(reply.arguments().value(0));
}

} // namespace

// In a test session there's no system bus, so nothing to show or change.
NetworkSettings::NetworkSettings(QObject *parent)
    : NetworkSettings(Buses::system(), parent)
{
}

NetworkSettings::NetworkSettings(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    qDBusRegisterMetaType<ConnectionSettings>();
    refresh();
}

// The watcher deletes itself once answered.
// NOLINTBEGIN(clang-analyzer-cplusplus.NewDeleteLeaks)
void NetworkSettings::call(const QDBusMessage &message, const Reply &onReply,
    const std::function<void(const QString &)> &onError)
{
    if (!m_bus.isConnected()) {
        return;
    }
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, onReply, onError] {
        const QDBusMessage reply = watcher->reply();
        if (reply.type() == QDBusMessage::ErrorMessage) {
            if (onError) {
                onError(reply.errorMessage());
            }
        } else {
            onReply(reply);
        }
        watcher->deleteLater();
    });
}
// NOLINTEND(clang-analyzer-cplusplus.NewDeleteLeaks)

void NetworkSettings::getAll(const QString &service, const QString &path, const QString &interface,
    const std::function<void(const QVariantMap &)> &use)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, properties, u"GetAll"_s);
    message << interface;
    call(message, [this, use](const QDBusMessage &reply) {
        use(qdbus_cast<QVariantMap>(reply.arguments().value(0)));
        Q_EMIT changed();
    });
}

void NetworkSettings::refresh()
{
    askDevices();
    askSaved();
    askName();
}

void NetworkSettings::askDevices()
{
    call(method(nmPath, nm, u"GetDevices"_s), [this](const QDBusMessage &reply) {
        m_wired = false;
        const QList<QDBusObjectPath> devices = paths(reply);
        for (const QDBusObjectPath &each : devices) {
            const QString path = each.path();
            getAll(nm, path, device, [this, path](const QVariantMap &all) {
                const uint type = all.value(u"DeviceType"_s).toUInt();
                if (type == ethernet && all.value(u"State"_s).toUInt() == activated) {
                    m_wired = true;
                } else if (type == wifiType && m_wifiDevice.isEmpty()
                    && all.value(u"Managed"_s).toBool()) {
                    // A card NetworkManager manages: not one it leaves
                    // alone, such as one working as an access point.
                    m_wifiDevice = path;
                    const QString sender = m_bus.interface() ? QString(nm) : QString();
                    m_bus.connect(sender, path, properties, u"PropertiesChanged"_s, this,
                        SLOT(deviceChanged(QString, QVariantMap, QStringList)));
                    askWifi();
                }
            });
        }
    });
    if (!m_wifiDevice.isEmpty()) {
        askWifi();
    }
}

void NetworkSettings::askWifi()
{
    call(method(m_wifiDevice, wireless, u"RequestScan"_s, { QVariantMap() }),
        [](const QDBusMessage &) { });
    askPoints();
}

// What the card saw last; deviceChanged() asks again once a scan ends.
void NetworkSettings::askPoints()
{
    const QString path = m_wifiDevice;
    getAll(nm, path, wireless, [this](const QVariantMap &all) {
        m_activePoint = qdbus_cast<QDBusObjectPath>(all.value(u"ActiveAccessPoint"_s)).path();
    });
    call(method(path, wireless, u"GetAllAccessPoints"_s), [this](const QDBusMessage &reply) {
        // The list changes once, when every point has answered, so the page
        // doesn't shrink and grow again while it's being read.
        struct Answers {
            QHash<QString, AccessPoint> points;
            qsizetype left = 0;
        };
        const auto answers = std::make_shared<Answers>();
        const QList<QDBusObjectPath> points = paths(reply);
        answers->left = points.size();
        const auto done = [this, answers] {
            if (--answers->left == 0) {
                m_points = answers->points;
                Q_EMIT changed();
            }
        };
        if (points.isEmpty()) {
            m_points.clear();
            Q_EMIT changed();
        }
        for (const QDBusObjectPath &each : points) {
            const QString point = each.path();
            QDBusMessage message
                = QDBusMessage::createMethodCall(nm, point, properties, u"GetAll"_s);
            message << QString(accessPoint);
            call(
                message,
                [answers, point, done](const QDBusMessage &got) {
                    const auto all = qdbus_cast<QVariantMap>(got.arguments().value(0));
                    // Privacy, or any WPA or RSN flag: a password is needed.
                    const bool secured = (all.value(u"Flags"_s).toUInt() & 1U) != 0
                        || all.value(u"WpaFlags"_s).toUInt() != 0
                        || all.value(u"RsnFlags"_s).toUInt() != 0;
                    answers->points.insert(point,
                        { QString::fromUtf8(all.value(u"Ssid"_s).toByteArray()),
                            int(all.value(u"Strength"_s).toUInt()), secured });
                    done();
                },
                // A point that went out of range before it answered.
                [done](const QString &) { done(); });
        }
    });
}

void NetworkSettings::askSaved()
{
    call(method(settingsPath, u"org.freedesktop.NetworkManager.Settings"_s, u"ListConnections"_s),
        [this](const QDBusMessage &reply) {
            m_saved.clear();
            const QList<QDBusObjectPath> saved = paths(reply);
            for (const QDBusObjectPath &each : saved) {
                const QString path = each.path();
                call(method(path, connection, u"GetSettings"_s),
                    [this, path](const QDBusMessage &got) {
                        const auto all = qdbus_cast<ConnectionSettings>(got.arguments().value(0));
                        const QByteArray ssid
                            = all.value(u"802-11-wireless"_s).value(u"ssid"_s).toByteArray();
                        if (!ssid.isEmpty()) {
                            m_saved.insert(QString::fromUtf8(ssid), path);
                            Q_EMIT changed();
                        }
                    });
            }
        });
}

void NetworkSettings::askName()
{
    getAll(hostname, hostnamePath, hostname, [this](const QVariantMap &all) {
        const QString fixed = all.value(u"StaticHostname"_s).toString();
        m_boxName = fixed.isEmpty() ? all.value(u"Hostname"_s).toString() : fixed;
    });
}

QVariantList NetworkSettings::networks() const
{
    QHash<QString, QVariantMap> best;
    for (auto point = m_points.cbegin(); point != m_points.cend(); ++point) {
        const AccessPoint &each = point.value();
        if (each.ssid.isEmpty()) {
            continue; // A hidden network: it can't be listed by name.
        }
        QVariantMap &shown = best[each.ssid];
        const bool connected = point.key() == m_activePoint || shown.value(u"connected"_s).toBool();
        if (shown.isEmpty() || each.strength > shown.value(u"strength"_s).toInt()) {
            shown = { { u"ssid"_s, each.ssid }, { u"strength"_s, each.strength },
                { u"secured"_s, each.secured }, { u"saved"_s, m_saved.contains(each.ssid) } };
        }
        shown.insert(u"connected"_s, connected);
    }
    QVariantList list(best.cbegin(), best.cend());
    std::sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
        const QVariantMap first = a.toMap();
        const QVariantMap second = b.toMap();
        if (first.value(u"connected"_s).toBool() != second.value(u"connected"_s).toBool()) {
            return first.value(u"connected"_s).toBool();
        }
        return first.value(u"strength"_s).toInt() > second.value(u"strength"_s).toInt();
    });
    return list;
}

void NetworkSettings::setJoining(const QString &ssid)
{
    if (m_joining != ssid) {
        m_joining = ssid;
        Q_EMIT joiningChanged();
    }
}

void NetworkSettings::join(const QString &ssid, const QString &password)
{
    if (m_wifiDevice.isEmpty() || !m_joining.isEmpty()) {
        Q_EMIT failed(u"join"_s, u"no Wi-Fi, or already joining"_s);
        return;
    }
    QString point = u"/"_s;
    bool secured = false;
    for (auto each = m_points.cbegin(); each != m_points.cend(); ++each) {
        if (each.value().ssid == ssid) {
            point = each.key();
            secured = each.value().secured;
        }
    }
    setJoining(ssid);
    m_added.clear();
    const auto refused = [this, ssid](const QString &reason) {
        setJoining({ });
        Q_EMIT failed(u"join"_s, reason);
    };
    if (m_saved.contains(ssid)) {
        call(
            method(nmPath, nm, u"ActivateConnection"_s,
                { QVariant::fromValue(QDBusObjectPath(m_saved.value(ssid))),
                    QVariant::fromValue(QDBusObjectPath(m_wifiDevice)),
                    QVariant::fromValue(QDBusObjectPath(point)) }),
            [](const QDBusMessage &) { }, refused);
        return;
    }
    // For the whole box: no "permissions" list, so not tied to one user.
    ConnectionSettings settings {
        { u"connection"_s, { { u"id"_s, ssid }, { u"type"_s, u"802-11-wireless"_s } } },
        { u"802-11-wireless"_s, { { u"ssid"_s, ssid.toUtf8() } } },
    };
    if (secured) {
        settings.insert(u"802-11-wireless-security"_s,
            { { u"key-mgmt"_s, u"wpa-psk"_s }, { u"psk"_s, password } });
    }
    call(
        method(nmPath, nm, u"AddAndActivateConnection"_s,
            { QVariant::fromValue(settings), QVariant::fromValue(QDBusObjectPath(m_wifiDevice)),
                QVariant::fromValue(QDBusObjectPath(point)) }),
        [this](const QDBusMessage &reply) {
            m_added = qdbus_cast<QDBusObjectPath>(reply.arguments().value(0)).path();
        },
        refused);
}

void NetworkSettings::deviceChanged(
    const QString &interface, const QVariantMap &changed, const QStringList &)
{
    if (interface == wireless && changed.contains(u"LastScan"_s)) {
        askPoints();
        return;
    }
    if (interface != device || !changed.contains(u"State"_s) || m_joining.isEmpty()) {
        return;
    }
    const uint state = changed.value(u"State"_s).toUInt();
    const QString ssid = m_joining;
    if (state == activated) {
        setJoining({ });
        Q_EMIT joined(ssid);
        refresh();
    } else if (state == deviceFailed) {
        // A wrong password isn't kept.
        if (!m_added.isEmpty()) {
            call(method(m_added, connection, u"Delete"_s), [](const QDBusMessage &) { });
            m_added.clear();
        }
        setJoining({ });
        Q_EMIT failed(u"join"_s, u"couldn't join %1"_s.arg(ssid));
        refresh();
    }
}

void NetworkSettings::forget(const QString &ssid)
{
    if (!m_saved.contains(ssid)) {
        return;
    }
    call(
        method(m_saved.value(ssid), connection, u"Delete"_s),
        [this](const QDBusMessage &) { refresh(); },
        [this](const QString &reason) { Q_EMIT failed(u"forget"_s, reason); });
}

void NetworkSettings::setBoxName(const QString &name)
{
    static const QRegularExpression valid(u"^[a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?$"_s);
    if (!valid.match(name).hasMatch()) {
        Q_EMIT failed(u"boxName"_s, u"not a name for the network"_s);
        return;
    }
    QDBusMessage message
        = QDBusMessage::createMethodCall(hostname, hostnamePath, hostname, u"SetStaticHostname"_s);
    message << name << false;
    call(
        message, [this](const QDBusMessage &) { askName(); },
        [this](const QString &reason) { Q_EMIT failed(u"boxName"_s, reason); });
}
