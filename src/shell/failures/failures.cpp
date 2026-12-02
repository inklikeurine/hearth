// SPDX-License-Identifier: GPL-3.0-or-later
#include "failures.h"

#include <KLazyLocalizedString>
#include <KLocalizedString>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QRegularExpression>
#include <QUrlQuery>

#include <unistd.h>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace {

struct Failure {
    const char *code;
    KLazyLocalizedString what;
    // Only what Hearth knows from outside.
    KLazyLocalizedString works;
    KLazyLocalizedString next;
};

constexpr std::array failures {
    Failure { "HEARTH-APP-001", kli18n("%1 couldn't start."),
        kli18n("Hearth and your other apps still work."),
        kli18n("Try it again. If it still doesn't start, remove the app and install it again.") },
    Failure { "HEARTH-APP-002", kli18n("%1 closed before it opened."),
        kli18n("Hearth and your other apps still work."),
        kli18n("Try it again. If it keeps happening, restart the box.") },
    Failure { "HEARTH-APP-003", kli18n("%1 stopped working and had to close."),
        kli18n("Hearth and your other apps still work."),
        kli18n("Open it again. If it keeps happening, restart the box.") },
    Failure { "HEARTH-POWER-001", kli18n("The box couldn't do that."),
        kli18n("It's still on, and everything else works."),
        kli18n("Try again. If it still can't, unplug it, wait ten seconds and plug it back in.") },
    // Last: what an unknown code shows, so a failure is never a blank screen.
    Failure { "HEARTH-SHELL-000", kli18n("Something went wrong."),
        kli18n("Hearth is still running."),
        kli18n("Try again. If it keeps happening, restart the box.") },
};

constexpr auto helpPages = "https://github.com/inklikeurine/hearth/wiki/"_L1;

// KEY=value lines, as os-release and sysfs's uevent files have them; quotes
// taken off.
QString valueIn(const QString &path, QLatin1StringView key)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return { };
    }
    // Read whole: sysfs files say they're 4096 bytes long, so atEnd() never comes.
    for (const QByteArrayList lines = file.readAll().split('\n'); const QByteArray &raw : lines) {
        const QString line = QString::fromUtf8(raw).trimmed();
        if (line.size() > key.size() && line.startsWith(key) && line.at(key.size()) == u'=') {
            QString value = line.sliced(key.size() + 1);
            if (value.size() >= 2 && (value.front() == u'"' || value.front() == u'\'')) {
                value = value.sliced(1, value.size() - 2);
            }
            return value;
        }
    }
    return { };
}

// Each graphics chip, as the kernel reports it: the maker, the driver and the
// chip's PCI ID, such as "Intel graphics (i915, 8086:5917)".
QStringList graphicsChips(const QString &root)
{
    static const QRegularExpression card(u"^card[0-9]+$"_s);
    const QDir drm(root + u"sys/class/drm"_s);
    QStringList chips;
    for (const QStringList cards = drm.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        const QString &name : cards) {
        const QString uevent = drm.filePath(name + u"/device/uevent"_s);
        const QString id = valueIn(uevent, "PCI_ID"_L1);
        if (!card.match(name).hasMatch() || id.isEmpty()) {
            continue;
        }
        const QString vendor = id.section(u':', 0, 0).toLower();
        const QString driver = valueIn(uevent, "DRIVER"_L1);
        QString maker;
        if (vendor == "8086"_L1) {
            maker = i18n("Intel graphics");
        } else if (vendor == "1002"_L1) {
            maker = i18n("AMD graphics");
        } else if (vendor == "10de"_L1) {
            maker = i18n("NVIDIA graphics");
        } else {
            maker = i18n("Graphics");
        }
        chips << i18nc("graphics maker (driver, chip ID)", "%1 (%2, %3)", maker, driver, id);
    }
    return chips;
}

} // namespace

FailureText Failures::describe(const QString &code, const QString &subject)
{
    auto found = std::find_if(failures.begin(), failures.end(),
        [&code](const Failure &failure) { return code == QLatin1String(failure.code); });
    if (found == failures.end()) {
        found = std::prev(failures.end());
    }
    const QString known = QString::fromLatin1(found->code);
    // Nothing else goes in: the address is on screen, and the box sends nothing.
    QUrl help(helpPages + known);
    help.setQuery(QUrlQuery { { u"version"_s, QStringLiteral(HEARTH_VERSION) } });
    const auto what = KLocalizedString(found->what);
    const bool named = QByteArrayView(found->what.untranslatedText()).contains("%1");
    return { known, named ? what.subs(subject).toString() : what.toString(),
        KLocalizedString(found->works).toString(), KLocalizedString(found->next).toString(), help };
}

QStringList Failures::codes()
{
    QStringList codes;
    for (const Failure &failure : failures) {
        codes << QString::fromLatin1(failure.code);
    }
    return codes;
}

QString Failures::details(const QString &root)
{
    QStringList parts { i18n("Hearth %1", QStringLiteral(HEARTH_VERSION)) };
    // mkosi writes the image's version into os-release; the dev box has none.
    if (const QString image = valueIn(root + u"etc/os-release"_s, "IMAGE_VERSION"_L1);
        !image.isEmpty()) {
        parts << i18n("Build %1", image);
    }
    parts << graphicsChips(root);
    const qint64 bytes = qint64(sysconf(_SC_PHYS_PAGES)) * sysconf(_SC_PAGE_SIZE);
    parts << i18n(
        "%1 memory", QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat));
    return parts.join(u" · "_s);
}
