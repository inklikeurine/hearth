// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// How the box is connected, as NetworkManager says. It opens no connection of its
// own: whether the internet answers beyond the network is NetworkManager's
// connectivity check, a small page from fedoraproject.org every 5 minutes.
class NetworkState : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Kind kind READ kind NOTIFY changed)
    // False while the box is on a network but can't reach the internet.
    Q_PROPERTY(bool internet READ internet NOTIFY changed)

public:
    enum Kind {
        Unknown, // NetworkManager isn't there to ask.
        None,
        Wired,
        Wifi
    };
    Q_ENUM(Kind)

    explicit NetworkState(QObject *parent = nullptr);
    NetworkState(const QDBusConnection &bus, QObject *parent);

    [[nodiscard]] Kind kind() const
    {
        return m_kind;
    }
    [[nodiscard]] bool internet() const
    {
        return m_internet;
    }

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void propertiesChanged(
        const QString &interface, const QVariantMap &changed, const QStringList &invalidated);

private:
    void ask();
    void use(const QVariantMap &properties);

    QDBusConnection m_bus;
    Kind m_kind = Unknown;
    bool m_internet = true;
    uint m_state = 0;
    QString m_type;
};
