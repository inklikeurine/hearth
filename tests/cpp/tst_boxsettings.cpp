// SPDX-License-Identifier: GPL-3.0-or-later
#include "boxsettings.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

// The shell's side of the Updates, Reset and Developer mode pages, on a scratch
// folder standing in for the box, with a stand-in for systemctl.
class TestBoxSettings : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_dir;

    [[nodiscard]] QString root() const
    {
        return m_dir->filePath(u"root"_s);
    }
    [[nodiscard]] QString systemctl() const
    {
        return m_dir->filePath(u"systemctl"_s);
    }
    void write(const QString &path, const QByteArray &text) const
    {
        const QString full = path.startsWith(u'/') ? path : root() + u'/' + path;
        QDir().mkpath(QFileInfo(full).path());
        QFile file(full);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    }
    // A systemctl that logs its arguments and ends with EXIT.
    void fakeSystemctl(int exit) const
    {
        write(systemctl(),
            "#!/bin/sh\necho \"$*\" >>'" + m_dir->filePath(u"systemctl.log"_s).toUtf8()
                + "'\necho 'refused' >&2\nexit " + QByteArray::number(exit) + "\n");
        QFile::setPermissions(systemctl(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }
    [[nodiscard]] QString systemctlLog() const
    {
        QFile file(m_dir->filePath(u"systemctl.log"_s));
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).trimmed()
                                              : QString();
    }

private Q_SLOTS:
    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        write(u"usr/lib/os-release"_s, "NAME=Fedora\nIMAGE_VERSION=0.2.0\n");
        fakeSystemctl(0);
    }

    void aFreshBox()
    {
        const BoxSettings box(root(), systemctl());
        QCOMPARE(box.version(), u"0.2.0"_s);
        QVERIFY(box.previousVersion().isEmpty());
        QVERIFY(!box.pausedUntil().isValid());
        QVERIFY(!box.updatesOff());
        QVERIFY(box.updateServer().isEmpty());
        QVERIFY(!box.lastCheck().isValid());
        QVERIFY(!box.ssh());
        QVERIFY(box.sshKeys().isEmpty());
        QVERIFY(!box.moreLogs());
        // Not named yet: the image's own name.
        QCOMPARE(box.boxName(), u"hearth"_s);
    }

    void readsWhatTheHelperWrote()
    {
        write(u"run/hearth/previous-version"_s, "0.1.0\n");
        write(u"var/lib/hearth/update-pause"_s, "until 2000000000\n");
        write(u"var/lib/hearth/update-server"_s, "http://10.0.2.2:8765/\n");
        write(u"var/lib/hearth/last-check"_s, "1900000000\n");
        write(u"var/lib/hearth/developer-ssh"_s, "on\n");
        write(u"var/lib/hearth/ssh-keys.txt"_s,
            "256 SHA256:abc me@laptop (ED25519)\n256 SHA256:def you@desk (ED25519)\n");
        write(u"var/lib/hearth/more-logs"_s, "on\n");
        write(u"etc/hostname"_s, "den\n");
        const BoxSettings box(root(), systemctl());
        QCOMPARE(box.previousVersion(), u"0.1.0"_s);
        QCOMPARE(box.pausedUntil(), QDateTime::fromSecsSinceEpoch(2000000000));
        QVERIFY(!box.updatesOff());
        QCOMPARE(box.updateServer(), u"http://10.0.2.2:8765/"_s);
        QCOMPARE(box.lastCheck(), QDateTime::fromSecsSinceEpoch(1900000000));
        QVERIFY(box.ssh());
        QCOMPARE(
            box.sshKeys(), (QStringList { u"me@laptop SHA256:abc"_s, u"you@desk SHA256:def"_s }));
        QVERIFY(box.moreLogs());
        QCOMPARE(box.boxName(), u"den"_s);
    }

    void aPauseThatsOverIsntOne()
    {
        write(u"var/lib/hearth/update-pause"_s, "until 1000\n");
        const BoxSettings box(root(), systemctl());
        QVERIFY(!box.pausedUntil().isValid());
    }

    void off()
    {
        write(u"var/lib/hearth/update-pause"_s, "off\n");
        const BoxSettings box(root(), systemctl());
        QVERIFY(box.updatesOff());
    }

    void changesGoThroughTheHelper()
    {
        BoxSettings box(root(), systemctl());
        QSignalSpy done(&box, &BoxSettings::done);
        box.change(u"updates-off"_s);
        QVERIFY(done.wait());
        QCOMPARE(done.at(0).at(0).toString(), u"updates-off"_s);
        QCOMPARE(systemctlLog(), u"start hearth-settings@updates-off.service"_s);
    }

    void onlyTheHelpersChanges()
    {
        BoxSettings box(root(), systemctl());
        QSignalSpy failed(&box, &BoxSettings::failed);
        box.change(u"poweroff"_s);
        box.change(u"updates-off.service other"_s);
        QCOMPARE(failed.count(), 2);
        QVERIFY(systemctlLog().isEmpty());
    }

    void saysWhenAChangeFails()
    {
        fakeSystemctl(1);
        BoxSettings box(root(), systemctl());
        QSignalSpy failed(&box, &BoxSettings::failed);
        box.change(u"ssh-on"_s);
        QVERIFY(failed.wait());
        QCOMPARE(failed.at(0).at(0).toString(), u"ssh-on"_s);
    }

    void anUpdateServerIsTheInstance()
    {
        BoxSettings box(root(), systemctl());
        QSignalSpy done(&box, &BoxSettings::done);
        box.setUpdateServer(u"http://10.0.2.2:8765/a-b"_s);
        QVERIFY(done.wait());
        // As systemd-escape writes it: the helper gets the address back.
        QCOMPARE(systemctlLog(),
            uR"(start hearth-settings-server@http:--10.0.2.2:8765-a\x2db.service)"_s);
    }

    void noServerIsHearthsOwn()
    {
        BoxSettings box(root(), systemctl());
        QSignalSpy done(&box, &BoxSettings::done);
        box.setUpdateServer(u"  "_s);
        QVERIFY(done.wait());
        QCOMPARE(systemctlLog(), u"start hearth-settings@update-server-default.service"_s);
    }

    void checkingNowRunsTheUpdater()
    {
        BoxSettings box(root(), systemctl());
        QSignalSpy done(&box, &BoxSettings::done);
        box.checkNow();
        QVERIFY(done.wait());
        QCOMPARE(systemctlLog(), u"start hearth-update.service"_s);
    }

    void keysFoundOnAStick()
    {
        BoxSettings box(root(), systemctl());
        write(u"run/hearth/ssh-keys-found.txt"_s, "256 SHA256:abc me@laptop (ED25519)\n");
        QCOMPARE(box.foundKeys(), (QStringList { u"me@laptop SHA256:abc"_s }));
        write(u"run/hearth/ssh-keys-found.txt"_s, "no-stick\n");
        QVERIFY(box.foundKeys().isEmpty());
        QCOMPARE(box.keySearch(), u"no-stick"_s);
    }
};

QTEST_GUILESS_MAIN(TestBoxSettings)
#include "tst_boxsettings.moc"
