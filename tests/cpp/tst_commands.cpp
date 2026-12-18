// SPDX-License-Identifier: GPL-3.0-or-later
#include "commandserver.h"
#include "pointerhider.h"

#include <memory>

#include <QFileInfo>
#include <QLocalSocket>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestCommands : public QObject {
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    // Runs hearth-send as labwc would. Returns its answer.
    QByteArray send(const QStringList &arguments, int *status = nullptr)
    {
        QProcess process;
        process.start(QStringLiteral(HEARTH_SEND), arguments);
        // Not waitForFinished(): the shell it talks to is this program.
        const bool ended
            = QTest::qWaitFor([&process] { return process.state() == QProcess::NotRunning; }, 5000);
        if (status) {
            *status = ended ? process.exitCode() : -1;
        }
        return process.readAllStandardOutput();
    }

private Q_SLOTS:
    void initTestCase()
    {
        qputenv("XDG_RUNTIME_DIR", QFile::encodeName(m_dir.path()));
        qputenv("WAYLAND_DISPLAY", "wayland-test");
    }

    void onlyThisUserCanConnect()
    {
        CommandServer server;
        QVERIFY(server.listen());
        const auto others = QFileDevice::ReadGroup | QFileDevice::WriteGroup
            | QFileDevice::ReadOther | QFileDevice::WriteOther;
        QVERIFY(!(QFileInfo(CommandServer::socketPath()).permissions() & others));
    }

    void passesCommandsOn()
    {
        CommandServer server;
        QVERIFY(server.listen());
        QSignalSpy command(&server, &CommandServer::command);
        int status = -1;
        send({ u"back"_s }, &status);
        QCOMPARE(status, 0);
        QTRY_COMPARE(command.count(), 1);
        QCOMPARE(command.at(0).at(0).toString(), u"back"_s);
    }

    void answersState()
    {
        CommandServer server;
        QVERIFY(server.listen());
        server.setProperty("state", QVariantMap { { u"home"_s, true } });
        QCOMPARE(send({ u"state"_s }), "{\"home\":true}\n");
    }

    void sendFailsWithNoShell()
    {
        int status = 0;
        send({ u"back"_s }, &status);
        QCOMPARE(status, 1);
    }

    // A display name with a folder in it would reach a socket somewhere else.
    void refusesOddDisplayNames()
    {
        qputenv("WAYLAND_DISPLAY", "../elsewhere/wayland-0");
        QCOMPARE(CommandServer::socketPath(), QString());
        CommandServer server;
        QVERIFY(!server.listen());
        int status = 0;
        send({ u"back"_s }, &status);
        QCOMPARE(status, 1);
        qputenv("WAYLAND_DISPLAY", "wayland-test");
    }

    void takesOverFromAShellThatCrashed()
    {
        {
            QFile left(CommandServer::socketPath());
            QVERIFY(left.open(QIODevice::WriteOnly));
        }
        CommandServer server;
        QVERIFY(server.listen());
    }

    void knowsTheKeyboard()
    {
        CommandServer server;
        QVERIFY(server.listen());
        QSignalSpy command(&server, &CommandServer::command);
        QSignalSpy connected(&server, &CommandServer::keyboardConnected);
        QVERIFY(!server.hidePointer());
        QLocalSocket keyboard;
        keyboard.connectToServer(CommandServer::socketPath());
        QVERIFY(keyboard.waitForConnected());
        keyboard.write("keyboard\nshown 1\ntextbox 1\n");
        keyboard.flush();
        QTRY_VERIFY(server.keyboardShown());
        QTRY_VERIFY(server.textBoxFocused());
        QCOMPARE(connected.count(), 1);

        server.hideKeyboard();
        server.sendBackspace();
        QVERIFY(server.hidePointer());
        QTRY_COMPARE(keyboard.bytesAvailable(), 28);
        QCOMPARE(keyboard.readAll(), "hide\nbackspace\nhide-pointer\n");

        keyboard.write("shown 0\n");
        keyboard.flush();
        QTRY_VERIFY(!server.keyboardShown());
        QVERIFY(server.textBoxFocused());
        QCOMPARE(command.count(), 0);

        // If it crashes, Backspace must not stay "delete".
        keyboard.abort();
        QTRY_VERIFY(!server.textBoxFocused());
    }

    // The shell closing while the keyboard is connected must not crash it.
    void closesWithTheKeyboardConnected()
    {
        auto server = std::make_unique<CommandServer>();
        QVERIFY(server->listen());
        QLocalSocket keyboard;
        keyboard.connectToServer(CommandServer::socketPath());
        QVERIFY(keyboard.waitForConnected());
        keyboard.write("keyboard\nshown 1\n");
        keyboard.flush();
        QTRY_VERIFY(server->keyboardShown());
        server.reset();
        QTRY_COMPARE(keyboard.state(), QLocalSocket::UnconnectedState);
    }

    // With no Wayland here, only the keyboard connecting makes it hide.
    void hidesThePointerWhenTheKeyboardConnects()
    {
        CommandServer server;
        QVERIFY(server.listen());
        PointerHider hider;
        hider.setCommandServer(&server);
        QLocalSocket keyboard;
        keyboard.connectToServer(CommandServer::socketPath());
        QVERIFY(keyboard.waitForConnected());
        keyboard.write("keyboard\n");
        keyboard.flush();
        QTRY_COMPARE(hider.hides(), 1);
        QTRY_COMPARE(keyboard.bytesAvailable(), 13);
        QCOMPARE(keyboard.readAll(), "hide-pointer\n");

        // Not while it's told not to, as over the screensaver.
        hider.setRunning(false);
        keyboard.abort();
        QLocalSocket again;
        again.connectToServer(CommandServer::socketPath());
        QVERIFY(again.waitForConnected());
        again.write("keyboard\n");
        again.flush();
        QTRY_VERIFY(server.hidePointer());
        QCOMPARE(hider.hides(), 1);
    }

    void knowsItsOwnKey_data()
    {
        QTest::addColumn<qint64>("ms");
        QTest::addColumn<bool>("own");
        QTest::newRow("right on the wait") << qint64(3000) << true;
        QTest::newRow("a little late") << qint64(3080) << true;
        QTest::newRow("someone used it just after") << qint64(3400) << false;
        QTest::newRow("someone used it after") << qint64(5000) << false;
        QTest::newRow("much later") << qint64(60'000) << false;
    }

    void knowsItsOwnKey()
    {
        QFETCH(qint64, ms);
        QFETCH(bool, own);
        QCOMPARE(PointerHider::isOwnEcho(ms, 3), own);
    }

    void dropsEndlessLines()
    {
        CommandServer server;
        QVERIFY(server.listen());
        QSignalSpy command(&server, &CommandServer::command);
        QLocalSocket socket;
        socket.connectToServer(CommandServer::socketPath());
        QVERIFY(socket.waitForConnected());
        socket.write(QByteArray(100'000, 'x'));
        socket.flush();
        QTRY_COMPARE(socket.state(), QLocalSocket::UnconnectedState);
        QCOMPARE(command.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TestCommands)
#include "tst_commands.moc"
