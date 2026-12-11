// SPDX-License-Identifier: GPL-3.0-or-later
#include "timeandlanguage.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusServer>
#include <QDBusVirtualObject>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

// Plays timedated and localed.
class PretendServices : public QDBusVirtualObject {
    Q_OBJECT

public:
    QString timeZone = u"UTC"_s;
    QStringList locale = { u"LANG=en_US.UTF-8"_s };
    QList<QVariantList> sets;
    bool refuse = false;

    [[nodiscard]] QString introspect(const QString &) const override
    {
        return { };
    }
    bool handleMessage(const QDBusMessage &message, const QDBusConnection &bus) override
    {
        const QString member = message.member();
        if (member == "GetAll"_L1) {
            bus.send(message.createReply(QVariant(message.path().contains("timedate"_L1)
                    ? QVariantMap { { u"Timezone"_s, timeZone } }
                    : QVariantMap { { u"Locale"_s, locale } })));
        } else if (member == "ListTimezones"_L1) {
            bus.send(message.createReply(
                // Old names too, as tzdata keeps them for links: a country,
                // an abbreviation, the "US" group.
                QStringList { u"America/New_York"_s, u"Europe/London"_s, u"GB"_s, u"EST"_s,
                    u"US/Eastern"_s, u"UTC"_s }));
        } else if (refuse) {
            bus.send(message.createErrorReply(QDBusError::AccessDenied, u"no"_s));
        } else {
            sets << QVariantList { member } + message.arguments();
            if (member == "SetTimezone"_L1) {
                timeZone = message.arguments().at(0).toString();
            } else if (member == "SetLocale"_L1) {
                locale = message.arguments().at(0).toStringList();
            }
            bus.send(message.createReply());
        }
        return true;
    }
};

class TestTimeAndLanguage : public QObject {
    Q_OBJECT

    QDBusServer m_server { u"unix:tmpdir=/tmp"_s };
    std::unique_ptr<QDBusConnection> m_theirs;
    PretendServices m_services;
    QTemporaryDir m_dir;
    int m_number = 0;

    // The other end of a fresh direct bus, which reaches nothing real.
    QDBusConnection bus()
    {
        m_theirs.reset();
        const QString name = u"pretend%1"_s.arg(++m_number);
        QDBusConnection ours = QDBusConnection::connectToPeer(m_server.address(), name);
        (void)QTest::qWaitFor([this] { return m_theirs != nullptr; });
        return ours;
    }
    [[nodiscard]] QString localectl() const
    {
        return m_dir.filePath(u"localectl"_s);
    }

private Q_SLOTS:
    void initTestCase()
    {
        connect(&m_server, &QDBusServer::newConnection, this, [this](const QDBusConnection &bus) {
            m_theirs = std::make_unique<QDBusConnection>(bus);
            m_theirs->registerVirtualObject(u"/"_s, &m_services, QDBusConnection::SubPath);
        });
        QFile script(localectl());
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\nprintf "
                     "'C.UTF-8\\nde_DE.UTF-8\\nde_DE.iso88591\\nen_GB.UTF-8\\nen_US.UTF-8\\n'\n");
        script.setPermissions(QFile::ReadOwner | QFile::ExeOwner);
    }
    void init()
    {
        m_services.timeZone = u"UTC"_s;
        m_services.locale = { u"LANG=en_US.UTF-8"_s };
        m_services.sets.clear();
        m_services.refuse = false;
    }

    void readsTheBox()
    {
        TimeAndLanguage settings(bus(), localectl());
        QTRY_COMPARE(settings.timeZone(), u"UTC"_s);
        // Only places in a continent or an ocean, and UTC.
        QTRY_COMPARE(settings.timeZones(),
            (QStringList { u"America/New_York"_s, u"Europe/London"_s, u"UTC"_s }));
        QCOMPARE(settings.language(), u"en_US.UTF-8"_s);
        // No region of its own: the language's.
        QCOMPARE(settings.region(), u"en_US.UTF-8"_s);
        QTRY_COMPARE(settings.locales(),
            (QStringList { u"C.UTF-8"_s, u"de_DE.UTF-8"_s, u"en_GB.UTF-8"_s, u"en_US.UTF-8"_s }));
        // Named in the same order, for the page's lists.
        QCOMPARE(settings.localeNames().size(), 4);
        QCOMPARE(settings.localeNames().at(1), u"Deutsch (Deutschland)"_s);
    }

    void namesLocalesInTheirOwnLanguage()
    {
        QCOMPARE(TimeAndLanguage::localeName(u"de_DE.UTF-8"_s), u"Deutsch (Deutschland)"_s);
        QCOMPARE(TimeAndLanguage::localeName(u"C.UTF-8"_s), u"C.UTF-8"_s);
    }

    void setsTheTimeZone()
    {
        TimeAndLanguage settings(bus(), localectl());
        // Only places in a continent or an ocean, and UTC.
        QTRY_COMPARE(settings.timeZones(),
            (QStringList { u"America/New_York"_s, u"Europe/London"_s, u"UTC"_s }));
        settings.setTimeZone(u"Europe/London"_s);
        QTRY_COMPARE(settings.timeZone(), u"Europe/London"_s);
        // Not interactive: polkit's rule decides, there's no password to ask for.
        QCOMPARE(
            m_services.sets.at(0), (QVariantList { u"SetTimezone"_s, u"Europe/London"_s, false }));
    }

    void onlyRealTimeZones()
    {
        TimeAndLanguage settings(bus(), localectl());
        // Only places in a continent or an ocean, and UTC.
        QTRY_COMPARE(settings.timeZones(),
            (QStringList { u"America/New_York"_s, u"Europe/London"_s, u"UTC"_s }));
        QSignalSpy failed(&settings, &TimeAndLanguage::failed);
        settings.setTimeZone(u"Mars/Olympus"_s);
        QCOMPARE(failed.count(), 1);
        QVERIFY(m_services.sets.isEmpty());
    }

    void theLanguageKeepsTheRegion()
    {
        m_services.locale = { u"LANG=en_US.UTF-8"_s, u"LC_TIME=en_GB.UTF-8"_s };
        TimeAndLanguage settings(bus(), localectl());
        QTRY_COMPARE(settings.locales().size(), 4);
        QTRY_COMPARE(settings.region(), u"en_GB.UTF-8"_s);
        settings.setLanguage(u"de_DE.UTF-8"_s);
        QTRY_COMPARE(settings.language(), u"de_DE.UTF-8"_s);
        QCOMPARE(settings.region(), u"en_GB.UTF-8"_s);
    }

    void theRegionIsHowThingsAreWritten()
    {
        TimeAndLanguage settings(bus(), localectl());
        QTRY_COMPARE(settings.locales().size(), 4);
        QTRY_COMPARE(settings.language(), u"en_US.UTF-8"_s);
        settings.setRegion(u"en_GB.UTF-8"_s);
        QTRY_COMPARE(settings.region(), u"en_GB.UTF-8"_s);
        QCOMPARE(settings.language(), u"en_US.UTF-8"_s);
        QCOMPARE(m_services.locale,
            (QStringList { u"LANG=en_US.UTF-8"_s, u"LC_TIME=en_GB.UTF-8"_s,
                u"LC_NUMERIC=en_GB.UTF-8"_s, u"LC_MONETARY=en_GB.UTF-8"_s,
                u"LC_MEASUREMENT=en_GB.UTF-8"_s, u"LC_PAPER=en_GB.UTF-8"_s }));
    }

    void onlyInstalledLocales()
    {
        TimeAndLanguage settings(bus(), localectl());
        QTRY_COMPARE(settings.locales().size(), 4);
        QSignalSpy failed(&settings, &TimeAndLanguage::failed);
        settings.setLanguage(u"de_DE.iso88591"_s);
        settings.setRegion(u"xx_XX.UTF-8"_s);
        QCOMPARE(failed.count(), 2);
        QVERIFY(m_services.sets.isEmpty());
    }

    void saysWhenItsRefused()
    {
        m_services.refuse = true;
        TimeAndLanguage settings(bus(), localectl());
        // Only places in a continent or an ocean, and UTC.
        QTRY_COMPARE(settings.timeZones(),
            (QStringList { u"America/New_York"_s, u"Europe/London"_s, u"UTC"_s }));
        QSignalSpy failed(&settings, &TimeAndLanguage::failed);
        settings.setTimeZone(u"Europe/London"_s);
        QVERIFY(failed.wait());
        QCOMPARE(failed.at(0).at(0).toString(), u"timeZone"_s);
    }

    void noBusNothingToShow()
    {
        const TimeAndLanguage settings(QDBusConnection(u"none"_s), localectl());
        QVERIFY(settings.timeZone().isEmpty());
        QVERIFY(settings.locales().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestTimeAndLanguage)
#include "tst_timeandlanguage.moc"
