// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDBusConnection>
#include <QDBusMessage>
#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

// The Network page's side of the system: Ethernet and Wi-Fi through
// NetworkManager, and the box's name through systemd's hostnamed. Networks are
// saved for the whole box, not one profile; the hearth-admin group may do that
// (/usr/share/polkit-1/rules.d/50-hearth-settings.rules).
class NetworkSettings : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // A cable is plugged in and connected.
    Q_PROPERTY(bool wired READ wired NOTIFY changed)
    // The box has Wi-Fi.
    Q_PROPERTY(bool wifi READ wifi NOTIFY changed)
    // Wi-Fi networks in range, strongest first, one per name: each with ssid,
    // strength (0 to 100), secured, connected and saved.
    Q_PROPERTY(QVariantList networks READ networks NOTIFY changed)
    // The box's name on the network, as in name.local.
    Q_PROPERTY(QString boxName READ boxName NOTIFY changed)
    // The network being joined; empty when none is.
    Q_PROPERTY(QString joining READ joining NOTIFY joiningChanged)

public:
    explicit NetworkSettings(QObject *parent = nullptr);
    NetworkSettings(const QDBusConnection &bus, QObject *parent);

    [[nodiscard]] bool wired() const
    {
        return m_wired;
    }
    [[nodiscard]] bool wifi() const
    {
        return !m_wifiDevice.isEmpty();
    }
    [[nodiscard]] QVariantList networks() const;
    [[nodiscard]] QString boxName() const
    {
        return m_boxName;
    }
    [[nodiscard]] QString joining() const
    {
        return m_joining;
    }

    // Asks everything again; Wi-Fi looks for networks too.
    Q_INVOKABLE void refresh();
    // Joins SSID; PASSWORD is only for a network not saved yet. joined() or failed().
    Q_INVOKABLE void join(const QString &ssid, const QString &password);
    Q_INVOKABLE void forget(const QString &ssid);
    // Lower-case letters, digits and "-", as a .local name allows.
    Q_INVOKABLE void setBoxName(const QString &name);

Q_SIGNALS:
    void changed();
    void joiningChanged();
    void joined(const QString &ssid);
    // WHAT: join, forget or boxName. REASON is for the log.
    void failed(const QString &what, const QString &reason);

private Q_SLOTS:
    void deviceChanged(const QString &interface, const QVariantMap &changed, const QStringList &);

private:
    struct AccessPoint {
        QString ssid;
        int strength = 0;
        bool secured = false;
    };
    using Reply = std::function<void(const QDBusMessage &)>;
    void call(const QDBusMessage &message, const Reply &onReply,
        const std::function<void(const QString &)> &onError = { });
    void getAll(const QString &service, const QString &path, const QString &interface,
        const std::function<void(const QVariantMap &)> &use);
    void askDevices();
    void askWifi();
    void askPoints();
    void askSaved();
    void askName();
    void setJoining(const QString &ssid);

    QDBusConnection m_bus;
    bool m_wired = false;
    QString m_wifiDevice;
    QString m_activePoint;
    QHash<QString, AccessPoint> m_points;
    // Each saved Wi-Fi network's connection, by name.
    QHash<QString, QString> m_saved;
    QString m_boxName;
    QString m_joining;
    // The connection made for the network being joined, removed if joining fails.
    QString m_added;
};
