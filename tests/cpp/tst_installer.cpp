// SPDX-License-Identifier: GPL-3.0-or-later
#include "installer.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

// Plays systemd-sysinstall: answers each call with the replies set for it.
class PretendSysInstall : public QObject {
    Q_OBJECT

public:
    QList<QByteArray> replies;
    QJsonObject lastCall;

    explicit PretendSysInstall(const QString &path)
    {
        m_server.listen(path);
        connect(&m_server, &QLocalServer::newConnection, this, [this] {
            QLocalSocket *client = m_server.nextPendingConnection();
            connect(client, &QLocalSocket::readyRead, this, [this, client] {
                const QByteArray call = client->readAll();
                lastCall = QJsonDocument::fromJson(call.left(call.indexOf('\0'))).object();
                for (const QByteArray &reply : std::as_const(replies)) {
                    client->write(reply + '\0');
                }
                client->flush();
            });
        });
    }

private:
    QLocalServer m_server;
};

class TestInstaller : public QObject {
    Q_OBJECT

    QTemporaryDir m_dir;

    [[nodiscard]] QString path() const
    {
        return m_dir.filePath(u"sysinstall"_s);
    }

private Q_SLOTS:
    void listsTheDrives()
    {
        PretendSysInstall sysinstall(path());
        sysinstall.replies = {
            R"({"parameters":{"node":"/dev/sda","vendor":"ATA ","model":"Seagate","sizeBytes":500107862016,"fit":"enough_free_space","minimalSizeBytes":16375628288},"continues":true})",
            R"({"parameters":{"node":"/dev/mmcblk0","sizeBytes":8000000000,"fit":"disk_too_small","minimalSizeBytes":16375628288}})",
        };
        Installer installer;
        installer.setProperty("socketPath", path());
        QSignalSpy listed(&installer, &Installer::listed);
        installer.listDrives();
        QVERIFY(listed.wait());
        QCOMPARE(sysinstall.lastCall.value("method"_L1).toString(),
            u"io.systemd.SysInstall.ListCandidateDevices"_s);
        QVERIFY(sysinstall.lastCall.value("more"_L1).toBool());
        const QVariantList drives = installer.drives();
        QCOMPARE(drives.size(), 2);
        const QVariantMap disk = drives.at(0).toMap();
        QCOMPARE(disk.value(u"node"_s).toString(), u"/dev/sda"_s);
        QCOMPARE(disk.value(u"name"_s).toString(), u"ATA Seagate"_s);
        QCOMPARE(disk.value(u"size"_s).toString(), u"500 GB"_s);
        QVERIFY(disk.value(u"fits"_s).toBool());
        const QVariantMap card = drives.at(1).toMap();
        QCOMPARE(card.value(u"name"_s).toString(), u"/dev/mmcblk0"_s);
        QVERIFY(!card.value(u"fits"_s).toBool());
        QCOMPARE(card.value(u"minimum"_s).toString(), u"16 GB"_s);
    }

    void installsWithProgress()
    {
        PretendSysInstall sysinstall(path());
        sysinstall.replies = {
            R"({"parameters":{"phase":"install_partitions","progress":50},"continues":true})",
            R"({"parameters":{"phase":"install_kernel"},"continues":true})",
            R"({"parameters":{}})",
        };
        Installer installer;
        installer.setProperty("socketPath", path());
        QList<int> seen;
        connect(
            &installer, &Installer::progressChanged, this, [&] { seen << installer.progress(); });
        QSignalSpy installed(&installer, &Installer::installed);
        installer.install(u"/dev/sda"_s);
        QVERIFY(installed.wait());
        const QJsonObject parameters = sysinstall.lastCall.value("parameters"_L1).toObject();
        QCOMPARE(parameters.value("node"_L1).toString(), u"/dev/sda"_s);
        QVERIFY(parameters.value("erase"_L1).toBool());
        QCOMPARE(seen, (QList<int> { 44, 89, 100 }));
    }

    void saysWhyItFailed()
    {
        PretendSysInstall sysinstall(path());
        sysinstall.replies = {
            R"({"error":"io.systemd.System","parameters":{"errnoName":"EPERM"}})",
        };
        Installer installer;
        installer.setProperty("socketPath", path());
        QSignalSpy failed(&installer, &Installer::failed);
        installer.install(u"/dev/sda"_s);
        QVERIFY(failed.wait());
        QCOMPARE(failed.at(0).at(0).toString(), u"io.systemd.System EPERM"_s);
    }

    void noInstallerHere()
    {
        Installer installer;
        installer.setProperty("socketPath", m_dir.filePath(u"nothing"_s));
        QSignalSpy failed(&installer, &Installer::failed);
        installer.listDrives();
        QTRY_COMPARE(failed.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestInstaller)
#include "tst_installer.moc"
