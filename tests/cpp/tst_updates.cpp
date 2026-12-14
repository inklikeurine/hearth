// SPDX-License-Identifier: GPL-3.0-or-later
#include "updates.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

// The shell's side of updates, on a scratch folder standing in for the box.
class TestUpdates : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_dir;

    [[nodiscard]] QString root() const
    {
        return m_dir->filePath(u"root"_s);
    }
    [[nodiscard]] QString state() const
    {
        return m_dir->filePath(u"state"_s);
    }
    void write(const QString &path, const QByteArray &text) const
    {
        const QString full = root() + u'/' + path;
        QDir().mkpath(QFileInfo(full).path());
        QFile file(full);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    }
    [[nodiscard]] static QDateTime later(std::chrono::minutes after)
    {
        return QDateTime::currentDateTime().addDuration(after);
    }

private Q_SLOTS:
    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        QDir().mkpath(root() + u"/run/hearth"_s);
    }

    void nothingWaiting()
    {
        Updates updates(root(), state());
        updates.setProperty("inputIdle", true);
        QSignalSpy restart(&updates, &Updates::restartNow);
        updates.checkAt(later(4h));
        QVERIFY(updates.ready().isEmpty());
        QCOMPARE(restart.count(), 0);
    }

    void restartsWhenQuiet()
    {
        write(u"run/hearth/update-ready"_s, "0.2.0\n");
        Updates updates(root(), state());
        QCOMPARE(updates.ready(), u"0.2.0"_s);
        updates.setProperty("inputIdle", true);
        QSignalSpy restart(&updates, &Updates::restartNow);
        updates.checkAt(later(30min));
        QCOMPARE(restart.count(), 1);
    }

    void noticesAnUpdateWhileRunning()
    {
        Updates updates(root(), state());
        updates.setProperty("inputIdle", true);
        QSignalSpy restart(&updates, &Updates::restartNow);
        write(u"run/hearth/update-ready"_s, "0.2.0\n");
        QTRY_COMPARE(updates.ready(), u"0.2.0"_s);
        QCOMPARE(restart.count(), 1);
    }

    void restartsWhenItGoesQuiet()
    {
        write(u"run/hearth/update-ready"_s, "0.2.0\n");
        Updates updates(root(), state());
        QSignalSpy restart(&updates, &Updates::restartNow);
        updates.setProperty("inputIdle", true);
        QCOMPARE(restart.count(), 1);
    }

    void neverWhilePressing()
    {
        write(u"run/hearth/update-ready"_s, "0.2.0\n");
        Updates updates(root(), state());
        QSignalSpy restart(&updates, &Updates::restartNow);
        QSignalSpy waiting(&updates, &Updates::waitingLong);
        updates.checkAt(later(30min));
        QCOMPARE(restart.count(), 0);
        QCOMPARE(waiting.count(), 0);
        updates.checkAt(later(3h));
        QCOMPARE(waiting.count(), 1);
        updates.checkAt(later(3h + 30min));
        QCOMPARE(waiting.count(), 1);
        QCOMPARE(restart.count(), 0);
    }

    void neverWhileSoundPlays()
    {
        write(u"run/hearth/update-ready"_s, "0.2.0\n");
        write(u"proc/asound/card0/pcm3p/sub0/status"_s, "state: RUNNING\nowner_pid   : 1\n");
        write(u"proc/asound/card0/pcm0c/sub0/status"_s, "closed\n");
        Updates updates(root(), state());
        updates.setProperty("inputIdle", true);
        QVERIFY(updates.audioPlaying());
        QSignalSpy restart(&updates, &Updates::restartNow);
        updates.checkAt(later(30min));
        QCOMPARE(restart.count(), 0);

        write(u"proc/asound/card0/pcm3p/sub0/status"_s, "closed\n");
        QVERIFY(!updates.audioPlaying());
        updates.checkAt(later(60min));
        QCOMPARE(restart.count(), 1);
    }

    void rollbackSaidOnce()
    {
        write(u"var/lib/hearth/rolled-back"_s, "0.3.0\n");
        {
            Updates updates(root(), state());
            QCOMPARE(updates.rolledBack(), u"0.3.0"_s);
            updates.markRollbackSeen();
            QVERIFY(updates.rolledBack().isEmpty());
        }
        QVERIFY(Updates(root(), state()).rolledBack().isEmpty());
        write(u"var/lib/hearth/rolled-back"_s, "0.4.0\n");
        QCOMPARE(Updates(root(), state()).rolledBack(), u"0.4.0"_s);
    }

    void checksFailingForAWeekSaidOnce()
    {
        const QDateTime now = QDateTime::currentDateTime();
        const auto since = [&](std::chrono::hours ago) {
            return QByteArray::number(now.addDuration(-ago).toSecsSinceEpoch()) + '\n';
        };
        {
            Updates updates(root(), state());
            QSignalSpy failing(&updates, &Updates::checksFailingLong);
            updates.checkFailingAt(now);
            QCOMPARE(failing.count(), 0);
            write(u"var/lib/hearth/failing-since"_s, since(6 * 24h));
            updates.checkFailingAt(now);
            QCOMPARE(failing.count(), 0);
            write(u"var/lib/hearth/failing-since"_s, since(7 * 24h));
            updates.checkFailingAt(now);
            QCOMPARE(failing.count(), 1);
            updates.checkFailingAt(now.addDuration(6h));
            QCOMPARE(failing.count(), 1);
        }
        {
            Updates updates(root(), state());
            QSignalSpy failing(&updates, &Updates::checksFailingLong);
            updates.checkFailingAt(now);
            QCOMPARE(failing.count(), 0);
            // Checks worked for a while, then failed for a week again.
            write(u"var/lib/hearth/failing-since"_s, since(8 * 24h));
            updates.checkFailingAt(now);
            QCOMPARE(failing.count(), 1);
        }
    }

    void reportsTheHomeScreen()
    {
        Updates(root(), state()).reportHome();
        QVERIFY(QFile::exists(root() + u"/run/hearth/home-shown"_s));

        QDir(root() + u"/run/hearth"_s).removeRecursively();
        Updates(root(), state()).reportHome();
        QVERIFY(!QFile::exists(root() + u"/run/hearth"_s));
    }
};

QTEST_GUILESS_MAIN(TestUpdates)
#include "tst_updates.moc"
