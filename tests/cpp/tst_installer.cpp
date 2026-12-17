// SPDX-License-Identifier: GPL-3.0-or-later
#include "installer.h"

#include <QDir>
#include <QFile>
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

    // The stick's system, as it's mounted.
    [[nodiscard]] QString stick() const
    {
        return m_dir.filePath(u"stick/"_s);
    }

    [[nodiscard]] Installer *installer()
    {
        auto *made = new Installer(this);
        made->setProperty("socketPath", path());
        made->setProperty("root", stick());
        return made;
    }

private Q_SLOTS:
    void initTestCase()
    {
        // Only the running version is known: the shell can't list the boot
        // partition, which only root may read.
        QVERIFY(QDir().mkpath(stick() + u"usr/lib"_s));
        QFile release(stick() + u"usr/lib/os-release"_s);
        QVERIFY(release.open(QIODevice::WriteOnly));
        release.write("NAME=\"Fedora Linux\"\nIMAGE_VERSION=0.2.0\n");
    }

    void listsTheDrives()
    {
        PretendSysInstall sysinstall(path());
        sysinstall.replies = {
            R"({"parameters":{"node":"/dev/sda","vendor":"ATA ","model":"Seagate","sizeBytes":500107862016,"fit":"enough_free_space","minimalSizeBytes":16375628288},"continues":true})",
            R"({"parameters":{"node":"/dev/mmcblk0","sizeBytes":8000000000,"fit":"disk_too_small","minimalSizeBytes":16375628288},"continues":true})",
            // A drive with another system on it, which the install erases: the
            // minimum counts what's there (the OptiPlex, 2026-12-16).
            R"({"parameters":{"node":"/dev/sdb","model":"Used","sizeBytes":500107862016,"fit":"insufficient_free_space","needFreeBytes":15745417216,"minimalSizeBytes":515853271552}})",
        };
        Installer &installer = *this->installer();
        QSignalSpy listed(&installer, &Installer::listed);
        installer.listDrives();
        QVERIFY(listed.wait());
        QCOMPARE(sysinstall.lastCall.value("method"_L1).toString(),
            u"io.systemd.SysInstall.ListCandidateDevices"_s);
        QVERIFY(sysinstall.lastCall.value("more"_L1).toBool());
        const QVariantList drives = installer.drives();
        QCOMPARE(drives.size(), 3);
        const QVariantMap disk = drives.at(0).toMap();
        QCOMPARE(disk.value(u"node"_s).toString(), u"/dev/sda"_s);
        QCOMPARE(disk.value(u"name"_s).toString(), u"ATA Seagate"_s);
        QCOMPARE(disk.value(u"size"_s).toString(), u"500 GB"_s);
        QVERIFY(disk.value(u"fits"_s).toBool());
        const QVariantMap card = drives.at(1).toMap();
        QCOMPARE(card.value(u"name"_s).toString(), u"/dev/mmcblk0"_s);
        QVERIFY(!card.value(u"fits"_s).toBool());
        QCOMPARE(card.value(u"minimum"_s).toString(), u"16 GB"_s);
        QVERIFY(drives.at(2).toMap().value(u"fits"_s).toBool());
    }

    void installsWithProgress()
    {
        PretendSysInstall sysinstall(path());
        sysinstall.replies = {
            R"({"parameters":{"phase":"install_partitions","progress":50},"continues":true})",
            R"({"parameters":{"phase":"install_kernel"},"continues":true})",
            R"({"parameters":{}})",
        };
        Installer &installer = *this->installer();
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

    void copiesTheBootFileUpdatesBring()
    {
        PretendSysInstall sysinstall(path());
        sysinstall.replies = { R"({"parameters":{}})" };
        Installer &installer = *this->installer();
        QSignalSpy installed(&installer, &Installer::installed);
        installer.install(u"/dev/sda"_s);
        QVERIFY(installed.wait());
        // Not the install boot file the stick started from: the box's boot
        // menu would offer "Install Hearth".
        QCOMPARE(sysinstall.lastCall.value("parameters"_L1)
                     .toObject()
                     .value("kernelImagePath"_L1)
                     .toString(),
            stick() + u"boot/EFI/Linux/hearth_0.2.0.efi"_s);
    }

    void refusesWithoutAVersion()
    {
        PretendSysInstall sysinstall(path());
        sysinstall.replies = { R"({"parameters":{}})" };
        Installer &installer = *this->installer();
        installer.setProperty("root", m_dir.filePath(u"nothing/"_s));
        QSignalSpy failed(&installer, &Installer::failed);
        installer.install(u"/dev/sda"_s);
        QTRY_COMPARE(failed.count(), 1);
        QVERIFY(sysinstall.lastCall.isEmpty());
    }

    void startedToInstall()
    {
        // The stick's boot file has it last (src/image/mkosi.postoutput).
        QVERIFY(Installer::startedToInstall("rw root=tmpfs hearth.installer\n"));
        QVERIFY(Installer::startedToInstall("rw hearth.installer quiet\n"));
        QVERIFY(!Installer::startedToInstall("rw hearth.recovery\n"));
    }

    void saysWhyItFailed()
    {
        PretendSysInstall sysinstall(path());
        sysinstall.replies = {
            R"({"error":"io.systemd.System","parameters":{"errnoName":"EPERM"}})",
        };
        Installer &installer = *this->installer();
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
