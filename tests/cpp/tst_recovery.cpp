// SPDX-License-Identifier: GPL-3.0-or-later
#include "recovery.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

// The shell's side of the recovery menu, on a scratch folder standing in for
// the box, with a stand-in for systemctl.
class TestRecovery : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_dir;

    [[nodiscard]] QString root() const
    {
        return m_dir->filePath(u"root"_s);
    }
    [[nodiscard]] QString settings() const
    {
        return m_dir->filePath(u"settings"_s);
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
    // A systemctl that logs its arguments, writes NEWS for the menu, and ends
    // with EXIT.
    void fakeSystemctl(int exit, const QByteArray &news = { }) const
    {
        QByteArray script
            = "#!/bin/sh\necho \"$*\" >>'" + m_dir->filePath(u"systemctl.log"_s).toUtf8() + "'\n";
        if (!news.isEmpty()) {
            script += "echo '" + news + "' >'" + root().toUtf8() + "/run/hearth/diagnostics'\n";
        }
        script += "echo 'refused' >&2\nexit " + QByteArray::number(exit) + "\n";
        write(systemctl(), script);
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
        QDir().mkpath(root() + u"/run/hearth"_s);
    }

    void usualStart()
    {
        const Recovery recovery(root(), settings(), systemctl());
        QVERIFY(recovery.reason().isEmpty());
        QVERIFY(!recovery.afterFailedStarts());
        QVERIFY(!recovery.safeMode());
        QVERIFY(recovery.previousVersion().isEmpty());
    }

    void afterFailedStarts()
    {
        write(u"run/hearth-recovery"_s, "3 starts in a row didn't reach the home screen\n");
        write(u"run/hearth/previous-version"_s, "0.1.0\n");
        const Recovery recovery(root(), settings(), systemctl());
        QVERIFY(!recovery.reason().isEmpty());
        QVERIFY(recovery.afterFailedStarts());
        QCOMPARE(recovery.previousVersion(), u"0.1.0"_s);
    }

    void chosenAtBootMenu()
    {
        write(u"run/hearth-recovery"_s, "chosen at the boot menu\n");
        const Recovery recovery(root(), settings(), systemctl());
        QVERIFY(!recovery.reason().isEmpty());
        QVERIFY(!recovery.afterFailedStarts());
    }

    void safeMode()
    {
        write(u"run/hearth/safe-mode"_s, "");
        QVERIFY(Recovery(root(), settings(), systemctl()).safeMode());
    }

    void reportShown()
    {
        Recovery(root(), settings(), systemctl()).reportShown();
        QVERIFY(QFile::exists(root() + u"/run/hearth/recovery-shown"_s));
    }

    void choiceStartsItsService()
    {
        fakeSystemctl(0);
        Recovery recovery(root(), settings(), systemctl());
        QSignalSpy done(&recovery, &Recovery::done);
        recovery.choose(u"previous"_s);
        QVERIFY(recovery.busy());
        QTRY_COMPARE(done.count(), 1);
        QCOMPARE(done.at(0).at(0).toString(), u"previous"_s);
        QCOMPARE(systemctlLog(), u"start hearth-recovery@previous.service"_s);
        QVERIFY(!recovery.busy());
    }

    void onlyTheMenusChoices()
    {
        fakeSystemctl(0);
        Recovery recovery(root(), settings(), systemctl());
        QSignalSpy failed(&recovery, &Recovery::failed);
        recovery.choose(u"../../poweroff"_s);
        QCOMPARE(failed.count(), 1);
        QVERIFY(systemctlLog().isEmpty());
    }

    void refusedChoice()
    {
        fakeSystemctl(1);
        Recovery recovery(root(), settings(), systemctl());
        QSignalSpy failed(&recovery, &Recovery::failed);
        recovery.choose(u"factory-reset"_s);
        QTRY_COMPARE(failed.count(), 1);
        QCOMPARE(failed.at(0).at(0).toString(), u"factory-reset"_s);
        QCOMPARE(failed.at(0).at(1).toString(), u"refused"_s);
    }

    void diagnosticsSaved()
    {
        fakeSystemctl(0, "hearth-diagnostics-20261209-210000");
        Recovery recovery(root(), settings(), systemctl());
        QSignalSpy done(&recovery, &Recovery::done);
        recovery.choose(u"diagnostics"_s);
        QTRY_COMPARE(done.count(), 1);
        QCOMPARE(done.at(0).at(1).toString(), u"hearth-diagnostics-20261209-210000"_s);
    }

    void diagnosticsWithoutStick()
    {
        fakeSystemctl(1, "no-stick");
        Recovery recovery(root(), settings(), systemctl());
        QSignalSpy failed(&recovery, &Recovery::failed);
        recovery.choose(u"diagnostics"_s);
        QTRY_COMPARE(failed.count(), 1);
        QCOMPARE(failed.at(0).at(1).toString(), u"no-stick"_s);
    }

    void diagnosticsNewsFromBeforeIsIgnored()
    {
        write(u"run/hearth/diagnostics"_s, "no-stick\n");
        fakeSystemctl(1);
        Recovery recovery(root(), settings(), systemctl());
        QSignalSpy failed(&recovery, &Recovery::failed);
        recovery.choose(u"diagnostics"_s);
        QTRY_COMPARE(failed.count(), 1);
        QCOMPARE(failed.at(0).at(1).toString(), u"refused"_s);
    }

    void noSystemctl()
    {
        Recovery recovery(root(), settings(), m_dir->filePath(u"missing"_s));
        QSignalSpy failed(&recovery, &Recovery::failed);
        recovery.choose(u"safe-mode"_s);
        QTRY_COMPARE(failed.count(), 1);
    }

    void resetSettings()
    {
        write(settings() + u"/shell.ini"_s, "[theme]\nname=light\n");
        write(settings() + u"/keyboard.ini"_s, "layout=alphabet\n");
        const Recovery recovery(root(), settings(), systemctl());
        QVERIFY(recovery.resetSettings());
        QVERIFY(!QDir(settings()).exists());
        QVERIFY2(recovery.resetSettings(), "nothing to reset is fine too");
    }
};

QTEST_GUILESS_MAIN(TestRecovery)
#include "tst_recovery.moc"
