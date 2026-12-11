// SPDX-License-Identifier: GPL-3.0-or-later
#include "timeandlanguage.h"

#include "buses.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace {

constexpr auto properties = "org.freedesktop.DBus.Properties"_L1;
constexpr auto timedate = "org.freedesktop.timedate1"_L1;
constexpr auto timedatePath = "/org/freedesktop/timedate1"_L1;
constexpr auto locale = "org.freedesktop.locale1"_L1;
constexpr auto localePath = "/org/freedesktop/locale1"_L1;
// What "region" sets: how dates, numbers, money, measures and paper are written.
const QStringList &regionVariables()
{
    static const QStringList all
        = { u"LC_TIME"_s, u"LC_NUMERIC"_s, u"LC_MONETARY"_s, u"LC_MEASUREMENT"_s, u"LC_PAPER"_s };
    return all;
}

} // namespace

// In a test session there's no system bus, so nothing to show or change.
TimeAndLanguage::TimeAndLanguage(QObject *parent)
    : TimeAndLanguage(Buses::system(), u"localectl"_s, parent)
{
}

TimeAndLanguage::TimeAndLanguage(
    const QDBusConnection &bus, const QString &localectl, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    if (!m_bus.isConnected()) {
        return;
    }
    ask();
    // A few hundred lines, once.
    auto *list = new QProcess(this);
    connect(list, &QProcess::finished, this, [this, list] {
        const QStringList lines = QString::fromUtf8(list->readAllStandardOutput()).split(u'\n');
        for (const QString &line : lines) {
            if (line.endsWith(u".UTF-8"_s)) {
                m_locales << line.trimmed();
            }
        }
        list->deleteLater();
        Q_EMIT changed();
    });
    list->start(localectl, { u"list-locales"_s, u"--no-pager"_s });
}

void TimeAndLanguage::ask()
{
    const auto getAll = [this](const QString &service, const QString &path,
                            const std::function<void(const QVariantMap &)> &use) {
        QDBusMessage call = QDBusMessage::createMethodCall(service, path, properties, u"GetAll"_s);
        call << service;
        auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, use] {
            const QDBusPendingReply<QVariantMap> reply = *watcher;
            if (!reply.isError()) {
                use(reply.value());
                Q_EMIT changed();
            }
            watcher->deleteLater();
        });
    };
    getAll(timedate, timedatePath,
        [this](const QVariantMap &all) { m_timeZone = all.value(u"Timezone"_s).toString(); });
    getAll(locale, localePath,
        [this](const QVariantMap &all) { m_locale = all.value(u"Locale"_s).toStringList(); });
    if (m_timeZones.isEmpty()) {
        const QDBusMessage call
            = QDBusMessage::createMethodCall(timedate, timedatePath, timedate, u"ListTimezones"_s);
        auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
            const QDBusPendingReply<QStringList> reply = *watcher;
            if (!reply.isError()) {
                // tzdata's continents and oceans: its other names, such as
                // "GB", "EST" or "US/Eastern", are older links to these.
                static const QRegularExpression placed(
                    u"^(Africa|America|Antarctica|Arctic|Asia|Atlantic|Australia|Europe|Indian|Pacific)/"_s);
                m_timeZones.clear();
                const QStringList all = reply.value();
                for (const QString &zone : all) {
                    if (zone == "UTC"_L1 || placed.match(zone).hasMatch()) {
                        m_timeZones << zone;
                    }
                }
                Q_EMIT changed();
            }
            watcher->deleteLater();
        });
    }
}

QString TimeAndLanguage::variable(const QString &name) const
{
    for (const QString &each : m_locale) {
        if (each.startsWith(name + u'=')) {
            return each.mid(name.size() + 1);
        }
    }
    return { };
}

QString TimeAndLanguage::language() const
{
    return variable(u"LANG"_s);
}

QString TimeAndLanguage::region() const
{
    const QString time = variable(u"LC_TIME"_s);
    return time.isEmpty() ? language() : time;
}

QStringList TimeAndLanguage::localeNames() const
{
    QStringList names;
    for (const QString &each : m_locales) {
        names << localeName(each);
    }
    return names;
}

QString TimeAndLanguage::localeName(const QString &locale)
{
    const QLocale found(locale.section(u'.', 0, 0));
    if (found.language() == QLocale::C) {
        return locale;
    }
    return u"%1 (%2)"_s.arg(found.nativeLanguageName(), found.nativeTerritoryName());
}

void TimeAndLanguage::setTimeZone(const QString &zone)
{
    if (!m_timeZones.contains(zone)) {
        Q_EMIT failed(u"timeZone"_s, u"not a time zone"_s);
        return;
    }
    QDBusMessage call
        = QDBusMessage::createMethodCall(timedate, timedatePath, timedate, u"SetTimezone"_s);
    call << zone << false;
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        const QDBusPendingReply<> reply = *watcher;
        if (reply.isError()) {
            Q_EMIT failed(u"timeZone"_s, reply.error().message());
        }
        ask();
        watcher->deleteLater();
    });
}

void TimeAndLanguage::setLanguage(const QString &locale)
{
    QStringList changed;
    for (const QString &each : std::as_const(m_locale)) {
        if (!each.startsWith(u"LANG="_s)) {
            changed << each;
        }
    }
    setLocale(u"language"_s, changed << u"LANG="_s + locale);
}

void TimeAndLanguage::setRegion(const QString &locale)
{
    QStringList changed;
    for (const QString &each : std::as_const(m_locale)) {
        if (!regionVariables().contains(each.section(u'=', 0, 0))) {
            changed << each;
        }
    }
    for (const QString &name : regionVariables()) {
        changed << name + u'=' + locale;
    }
    setLocale(u"region"_s, changed);
}

// The watcher deletes itself once answered.
// NOLINTBEGIN(clang-analyzer-cplusplus.NewDeleteLeaks)
void TimeAndLanguage::setLocale(const QString &what, const QStringList &changed)
{
    const QString chosen = changed.constLast().section(u'=', 1);
    if (!m_locales.contains(chosen)) {
        Q_EMIT failed(what, u"not an installed locale"_s);
        return;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(locale, localePath, locale, u"SetLocale"_s);
    call << changed << false;
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, what] {
        const QDBusPendingReply<> reply = *watcher;
        if (reply.isError()) {
            Q_EMIT failed(what, reply.error().message());
        }
        ask();
        watcher->deleteLater();
    });
}
// NOLINTEND(clang-analyzer-cplusplus.NewDeleteLeaks)
