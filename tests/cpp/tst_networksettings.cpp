// SPDX-License-Identifier: GPL-3.0-or-later
#include "networksettings.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusServer>
#include <QDBusVirtualObject>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

using ConnectionSettings = QMap<QString, QVariantMap>;
Q_DECLARE_METATYPE(ConnectionSettings)

namespace {

QVariant path(const QString &name)
{
    return QVariant::fromValue(QDBusObjectPath(name));
}

QVariant paths(const QStringList &names)
{
    QList<QDBusObjectPath> all;
    for (const QString &name : names) {
        all << QDBusObjectPath(name);
    }
    return QVariant::fromValue(all);
}

} // namespace

// Plays NetworkManager, with a cable and Wi-Fi, and hostnamed.
class PretendServices : public QDBusVirtualObject {
    Q_OBJECT

public:
    // What was asked of them, as "Method /path".
    QStringList calls;
    ConnectionSettings added;
    // The Wi-Fi card each join asked for.
    QStringList joinedWith;
    QString name = u"hearth"_s;
    bool refuse = false;

    [[nodiscard]] QString introspect(const QString &) const override
    {
        return { };
    }
    bool handleMessage(const QDBusMessage &message, const QDBusConnection &bus) override
    {
        const QString member = message.member();
        const QString at = message.path();
        if (member != "GetAll"_L1) {
            calls << member + u' ' + at;
        }
        if (refuse && member != "GetAll"_L1) {
            bus.send(message.createErrorReply(QDBusError::AccessDenied, u"no"_s));
        } else if (member == "GetAll"_L1) {
            bus.send(message.createReply(QVariant(all(at, message.arguments().at(0).toString()))));
        } else if (member == "GetDevices"_L1) {
            bus.send(message.createReply(paths({ u"/dev/1"_s, u"/dev/2"_s, u"/dev/3"_s })));
        } else if (member == "GetAllAccessPoints"_L1) {
            bus.send(message.createReply(
                paths({ u"/ap/1"_s, u"/ap/2"_s, u"/ap/3"_s, u"/ap/4"_s, u"/ap/5"_s })));
        } else if (member == "ListConnections"_L1) {
            bus.send(message.createReply(paths({ u"/conn/1"_s, u"/conn/2"_s })));
        } else if (member == "GetSettings"_L1) {
            ConnectionSettings settings { { u"connection"_s, { { u"id"_s, u"x"_s } } } };
            if (at == "/conn/1"_L1) {
                settings.insert(u"802-11-wireless"_s, { { u"ssid"_s, QByteArray("Home") } });
            }
            bus.send(message.createReply(QVariant::fromValue(settings)));
        } else if (member == "AddAndActivateConnection"_L1) {
            added = qdbus_cast<ConnectionSettings>(message.arguments().at(0));
            joinedWith << qdbus_cast<QDBusObjectPath>(message.arguments().at(1)).path();
            bus.send(message.createReply({ path(u"/conn/new"_s), path(u"/active/1"_s) }));
        } else if (member == "ActivateConnection"_L1) {
            joinedWith << qdbus_cast<QDBusObjectPath>(message.arguments().at(1)).path();
            bus.send(message.createReply(path(u"/active/1"_s)));
        } else if (member == "SetStaticHostname"_L1) {
            name = message.arguments().at(0).toString();
            bus.send(message.createReply());
        } else {
            bus.send(message.createReply());
        }
        return true;
    }

private:
    [[nodiscard]] QVariantMap all(const QString &at, const QString &interface) const
    {
        if (interface.endsWith("hostname1"_L1)) {
            return { { u"StaticHostname"_s, name }, { u"Hostname"_s, name } };
        }
        if (interface.endsWith("Device"_L1)) {
            // A cable; the Wi-Fi card; a second Wi-Fi card NetworkManager
            // leaves alone, such as one working as an access point.
            const QHash<QString, QVariantMap> devices {
                { u"/dev/1"_s,
                    { { u"DeviceType"_s, 1U }, { u"State"_s, 100U }, { u"Managed"_s, true } } },
                { u"/dev/2"_s,
                    { { u"DeviceType"_s, 2U }, { u"State"_s, 30U }, { u"Managed"_s, true } } },
                { u"/dev/3"_s,
                    { { u"DeviceType"_s, 2U }, { u"State"_s, 10U }, { u"Managed"_s, false } } },
            };
            return devices.value(at);
        }
        if (interface.endsWith("Wireless"_L1)) {
            return { { u"ActiveAccessPoint"_s, path(u"/ap/2"_s) } };
        }
        // Home twice, the nearer one not the one joined; an open café; a
        // hidden one; a neighbour's, with a password.
        const QHash<QString, QVariantMap> points {
            { u"/ap/1"_s, point("Home", 80, 0x2) },
            { u"/ap/2"_s, point("Home", 40, 0x2) },
            { u"/ap/3"_s, point("Cafe", 60, 0) },
            { u"/ap/4"_s, point("", 90, 0x2) },
            { u"/ap/5"_s, point("Next door", 20, 0x2) },
        };
        return points.value(at);
    }
    static QVariantMap point(const QByteArray &ssid, int strength, uint rsn)
    {
        return { { u"Ssid"_s, ssid }, { u"Strength"_s, QVariant::fromValue(uchar(strength)) },
            { u"Flags"_s, 0U }, { u"WpaFlags"_s, 0U }, { u"RsnFlags"_s, rsn } };
    }
};

class TestNetworkSettings : public QObject {
    Q_OBJECT

    QDBusServer m_server { u"unix:tmpdir=/tmp"_s };
    std::unique_ptr<QDBusConnection> m_theirs;
    PretendServices m_services;
    int m_number = 0;

    QDBusConnection bus()
    {
        m_theirs.reset();
        QDBusConnection ours
            = QDBusConnection::connectToPeer(m_server.address(), u"pretend%1"_s.arg(++m_number));
        (void)QTest::qWaitFor([this] { return m_theirs != nullptr; });
        return ours;
    }
    // The Wi-Fi card reaches STATE.
    void wifiState(uint state)
    {
        QDBusMessage signal = QDBusMessage::createSignal(
            u"/dev/2"_s, u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s);
        signal << u"org.freedesktop.NetworkManager.Device"_s
               << QVariantMap { { u"State"_s, state } } << QStringList();
        m_theirs->send(signal);
    }
    // Everything asked and answered, then a clean list of calls.
    void ready(const NetworkSettings &settings)
    {
        QTRY_COMPARE(settings.networks().size(), 3);
        QTRY_VERIFY(find(settings, u"Home"_s).value(u"saved"_s).toBool());
        QTRY_VERIFY(find(settings, u"Home"_s).value(u"connected"_s).toBool());
        m_services.calls.clear();
    }
    static QVariantMap find(const NetworkSettings &settings, const QString &ssid)
    {
        const QVariantList all = settings.networks();
        for (const QVariant &each : all) {
            if (each.toMap().value(u"ssid"_s) == ssid) {
                return each.toMap();
            }
        }
        return { };
    }

private Q_SLOTS:
    void initTestCase()
    {
        qDBusRegisterMetaType<ConnectionSettings>();
        connect(&m_server, &QDBusServer::newConnection, this, [this](const QDBusConnection &bus) {
            m_theirs = std::make_unique<QDBusConnection>(bus);
            m_theirs->registerVirtualObject(u"/"_s, &m_services, QDBusConnection::SubPath);
        });
    }
    void init()
    {
        m_services.calls.clear();
        m_services.added.clear();
        m_services.joinedWith.clear();
        m_services.name = u"hearth"_s;
        m_services.refuse = false;
    }

    void listsWhatsThere()
    {
        const NetworkSettings settings(bus(), nullptr);
        QTRY_VERIFY(m_services.calls.contains(u"RequestScan /dev/2"_s));
        ready(settings);
        QVERIFY(settings.wired());
        QVERIFY(settings.wifi());
        const QVariantMap home = find(settings, u"Home"_s);
        // Joined, so first; as strong as its nearest point.
        QCOMPARE(settings.networks().at(0).toMap().value(u"ssid"_s), u"Home"_s);
        QVERIFY(home.value(u"connected"_s).toBool());
        QCOMPARE(home.value(u"strength"_s).toInt(), 80);
        QVERIFY(home.value(u"secured"_s).toBool());
        const QVariantMap cafe = find(settings, u"Cafe"_s);
        QVERIFY(!cafe.value(u"secured"_s).toBool());
        QVERIFY(!cafe.value(u"saved"_s).toBool());
        QVERIFY(!cafe.value(u"connected"_s).toBool());
        QCOMPARE(settings.networks().at(1).toMap().value(u"ssid"_s), u"Cafe"_s);
        QTRY_COMPARE(settings.boxName(), u"hearth"_s);
    }

    void joinsAnOpenOneForTheWholeBox()
    {
        NetworkSettings settings(bus(), nullptr);
        ready(settings);
        QSignalSpy joined(&settings, &NetworkSettings::joined);
        settings.join(u"Cafe"_s, u"ignored"_s);
        QCOMPARE(settings.joining(), u"Cafe"_s);
        QTRY_VERIFY(m_services.calls.contains(
            u"AddAndActivateConnection /org/freedesktop/NetworkManager"_s));
        QCOMPARE(m_services.added.value(u"802-11-wireless"_s).value(u"ssid"_s).toByteArray(),
            QByteArray("Cafe"));
        // Open: no password sent. No permissions list: the whole box's.
        QVERIFY(!m_services.added.contains(u"802-11-wireless-security"_s));
        QVERIFY(!m_services.added.value(u"connection"_s).contains(u"permissions"_s));
        wifiState(100);
        QVERIFY(joined.wait());
        QCOMPARE(joined.at(0).at(0).toString(), u"Cafe"_s);
        QVERIFY(settings.joining().isEmpty());
    }

    void sendsThePasswordForASecuredOne()
    {
        NetworkSettings settings(bus(), nullptr);
        ready(settings);
        settings.join(u"Next door"_s, u"letmein1"_s);
        QTRY_VERIFY(!m_services.added.isEmpty());
        const QVariantMap security = m_services.added.value(u"802-11-wireless-security"_s);
        QCOMPARE(security.value(u"key-mgmt"_s).toString(), u"wpa-psk"_s);
        QCOMPARE(security.value(u"psk"_s).toString(), u"letmein1"_s);
        // With the card NetworkManager manages, which saw the network.
        QCOMPARE(m_services.joinedWith, QStringList { u"/dev/2"_s });
    }

    void aSavedOneNeedsNoPassword()
    {
        NetworkSettings settings(bus(), nullptr);
        ready(settings);
        settings.join(u"Home"_s, { });
        QTRY_VERIFY(
            m_services.calls.contains(u"ActivateConnection /org/freedesktop/NetworkManager"_s));
        QVERIFY(m_services.added.isEmpty());
        QCOMPARE(m_services.joinedWith, QStringList { u"/dev/2"_s });
    }

    void aFailedJoinIsntKept()
    {
        NetworkSettings settings(bus(), nullptr);
        ready(settings);
        QSignalSpy failed(&settings, &NetworkSettings::failed);
        settings.join(u"Next door"_s, u"wrong-one"_s);
        QTRY_VERIFY(m_services.calls.contains(
            u"AddAndActivateConnection /org/freedesktop/NetworkManager"_s));
        QTest::qWait(50); // The new connection's path is back.
        wifiState(120);
        QVERIFY(failed.wait());
        QCOMPARE(failed.at(0).at(0).toString(), u"join"_s);
        QTRY_VERIFY(m_services.calls.contains(u"Delete /conn/new"_s));
        QVERIFY(settings.joining().isEmpty());
    }

    void forgetsASavedOne()
    {
        NetworkSettings settings(bus(), nullptr);
        ready(settings);
        settings.forget(u"Cafe"_s); // Not saved: nothing to forget.
        settings.forget(u"Home"_s);
        QTRY_VERIFY(m_services.calls.contains(u"Delete /conn/1"_s));
        QCOMPARE(m_services.calls.filter(u"Delete"_s).size(), 1);
    }

    void saysWhenItsRefused()
    {
        NetworkSettings settings(bus(), nullptr);
        ready(settings);
        m_services.refuse = true;
        QSignalSpy failed(&settings, &NetworkSettings::failed);
        settings.join(u"Cafe"_s, { });
        QVERIFY(failed.wait());
        QVERIFY(settings.joining().isEmpty());
    }

    void namesTheBox()
    {
        NetworkSettings settings(bus(), nullptr);
        QTRY_COMPARE(settings.boxName(), u"hearth"_s);
        settings.setBoxName(u"living-room"_s);
        QTRY_COMPARE(settings.boxName(), u"living-room"_s);
        QVERIFY(m_services.calls.contains(u"SetStaticHostname /org/freedesktop/hostname1"_s));
    }

    void onlyNamesALocalNameAllows()
    {
        NetworkSettings settings(bus(), nullptr);
        QSignalSpy failed(&settings, &NetworkSettings::failed);
        for (const QString &name : { u""_s, u"Living Room"_s, u"-edge"_s, u"a.b"_s }) {
            settings.setBoxName(name);
        }
        QCOMPARE(failed.count(), 4);
        QVERIFY(!m_services.calls.join(u' ').contains(u"SetStaticHostname"_s));
    }

    void noBusNothingToShow()
    {
        const NetworkSettings settings(QDBusConnection(u"none"_s), nullptr);
        QVERIFY(!settings.wifi());
        QVERIFY(settings.networks().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestNetworkSettings)
#include "tst_networksettings.moc"
