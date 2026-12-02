// SPDX-License-Identifier: GPL-3.0-or-later
#include "failures.h"
#include "qrcode.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QRegularExpression>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>

using namespace Qt::StringLiterals;

namespace {

// An OS image's os-release, and two graphics chips with one screen plugged in.
void fakeBox(const QTemporaryDir &root)
{
    const auto write = [&root](const QString &path, const QByteArray &text) {
        QVERIFY(QDir(root.path()).mkpath(QFileInfo(path).path()));
        QFile file(root.filePath(path));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    };
    write(u"etc/os-release"_s, "NAME=Hearth\nIMAGE_VERSION=\"2026.11.30\"\n");
    write(u"sys/class/drm/card1/device/uevent"_s, "DRIVER=i915\nPCI_ID=8086:5917\n");
    write(u"sys/class/drm/card1-HDMI-A-1/device/uevent"_s, "DRIVER=i915\nPCI_ID=8086:5917\n");
    write(u"sys/class/drm/card2/device/uevent"_s, "DRIVER=amdgpu\nPCI_ID=1002:15DD\n");
}

} // namespace

class TestFailures : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void codesAreReadableAndUsedOnce()
    {
        static const QRegularExpression format(u"^HEARTH-[A-Z]+-[0-9]{3}$"_s);
        QSet<QString> seen;
        for (const QStringList codes = Failures::codes(); const QString &code : codes) {
            QVERIFY2(format.match(code).hasMatch(), qPrintable(code));
            QVERIFY2(!seen.contains(code), qPrintable(code));
            seen << code;
        }
    }

    void everyCodeSaysWhatHappenedAndWhatToDo()
    {
        for (const QStringList codes = Failures::codes(); const QString &code : codes) {
            const FailureText text = Failures::describe(code, u"The app"_s);
            QCOMPARE(text.code, code);
            // One sentence.
            QCOMPARE(text.what.count(u'.'), 1);
            QVERIFY2(text.what.endsWith(u'.'), qPrintable(text.what));
            QVERIFY(!text.what.contains(u'%'));
            QVERIFY(!text.next.isEmpty());
            QVERIFY(!text.next.contains(u'%'));
            QVERIFY(!text.works.isEmpty());
            QVERIFY(!text.works.contains(u'%'));
        }
        QCOMPARE(
            Failures::describe(u"HEARTH-APP-001"_s, u"Test"_s).what, u"Test couldn't start."_s);
    }

    void anAppsNameIsNeverReadAsAPattern()
    {
        const QString name = u"100%1 <b>Real</b> %2"_s;
        QCOMPARE(Failures::describe(u"HEARTH-APP-001"_s, name).what, name + u" couldn't start."_s);
    }

    void theHelpAddressCarriesWhatTheBoxIsButNotTheAppsName()
    {
        QTemporaryDir root;
        fakeBox(root);
        const QUrl help
            = Failures::describe(u"HEARTH-APP-001"_s, u"Secret name"_s, root.path() + u'/').help;
        QCOMPARE(help.adjusted(QUrl::RemoveQuery).toString(),
            u"https://github.com/inklikeurine/hearth/wiki/HEARTH-APP-001"_s);
        const QUrlQuery query(help);
        QCOMPARE(query.queryItemValue(u"version"_s), u"" EXPECTED_VERSION ""_s);
        QCOMPARE(query.queryItemValue(u"build"_s), u"2026.11.30"_s);
        QCOMPARE(query.queryItemValue(u"graphics"_s), u"i915 8086:5917,amdgpu 1002:15DD"_s);
        QVERIFY2(query.queryItemValue(u"memory"_s).endsWith(u" GB"_s), qPrintable(help.toString()));
        QVERIFY(!help.toString().contains(u"Secret"_s));

        // Outside an image, with no graphics chip found: only what's known.
        QTemporaryDir empty;
        const QUrlQuery bare(
            Failures::describe(u"HEARTH-APP-001"_s, { }, empty.path() + u'/').help);
        QVERIFY(!bare.hasQueryItem(u"build"_s));
        QVERIFY(!bare.hasQueryItem(u"graphics"_s));
        QVERIFY(bare.hasQueryItem(u"memory"_s));
    }

    void theBottomLineSaysWhatTheBoxIs()
    {
        QTemporaryDir root;
        fakeBox(root);
        const QString details = Failures::details(root.path() + u'/');
        QVERIFY2(details.startsWith(u"Hearth " EXPECTED_VERSION
                                    " · Build 2026.11.30 · Intel graphics (i915, 8086:5917)"
                                    " · AMD graphics (amdgpu, 1002:15DD) · "_s),
            qPrintable(details));
        QVERIFY2(details.endsWith(u" memory"_s), qPrintable(details));

        // The real /sys too: its files say they're 4096 bytes long, whatever they hold.
        QVERIFY(Failures::details().startsWith(u"Hearth "_s));

        // Outside an image, with no graphics chip found.
        QTemporaryDir empty;
        QVERIFY(
            Failures::details(empty.path() + u'/').startsWith(u"Hearth " EXPECTED_VERSION " · "_s));
    }

    void anUnknownCodeStillSaysSomething()
    {
        const FailureText text = Failures::describe(u"HEARTH-NOPE-999"_s);
        QCOMPARE(text.code, u"HEARTH-SHELL-000"_s);
        QVERIFY(!text.what.isEmpty());
    }

    void theListInTheDocsIsTheSame()
    {
        QFile docs(QStringLiteral(ERROR_CODES_DOC));
        QVERIFY(docs.open(QIODevice::ReadOnly));
        static const QRegularExpression row(
            u"^\\| (HEARTH-[A-Z]+-[0-9]{3}) \\|"_s, QRegularExpression::MultilineOption);
        QStringList listed;
        auto rows = row.globalMatch(QString::fromUtf8(docs.readAll()));
        while (rows.hasNext()) {
            listed << rows.next().captured(1);
        }
        QCOMPARE(listed, Failures::codes());
    }

    void qrCodeIsBlackOnWhiteWithAnEdge()
    {
        QrCode code;
        code.setText(u"https://example.org/"_s);
        QVERIFY(code.modules() >= 21);
        code.setSize({ 400, 400 });
        QImage image(400, 400, QImage::Format_RGB32);
        image.fill(Qt::red);
        QPainter painter(&image);
        code.paint(&painter);
        painter.end();
        const int module = 400 / (code.modules() + 8);
        const int corner = (400 - module * code.modules()) / 2;
        QCOMPARE(image.pixelColor(0, 0), QColor(Qt::white));
        QCOMPARE(image.pixelColor(corner - 1, corner - 1), QColor(Qt::white));
        // The square in a QR code's corner starts with a dark line.
        QCOMPARE(image.pixelColor(corner + 1, corner + 1), QColor(Qt::black));
        QCOMPARE(image.pixelColor(corner + 6 * module + 1, corner + 1), QColor(Qt::black));
        QCOMPARE(image.pixelColor(corner + module + 1, corner + module + 1), QColor(Qt::white));
    }

    void qrCodeSaysWhenTheTextIsTooLong()
    {
        QrCode code;
        code.setText(QString(10'000, u'x'));
        QCOMPARE(code.modules(), 0);
    }
};

QTEST_MAIN(TestFailures)
#include "tst_failures.moc"
