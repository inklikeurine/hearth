// SPDX-License-Identifier: GPL-3.0-or-later
#include "screensaverinhibits.h"

#include "buses.h"

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Held at once by one app; a player needs one.
constexpr qsizetype mostPerApp = 10;
constexpr qsizetype longestText = 60;

} // namespace

ScreenSaverInhibits::ScreenSaverInhibits(QObject *parent)
    : QObject(parent)
{
    auto *adaptor = new ScreenSaverAdaptor(this);
    connect(this, &ScreenSaverInhibits::activeChanged, adaptor,
        [this, adaptor] { Q_EMIT adaptor->ActiveChanged(m_active); });
    m_watcher.setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(&m_watcher, &QDBusServiceWatcher::serviceUnregistered, this,
        &ScreenSaverInhibits::callerLeft);
}

void ScreenSaverInhibits::componentComplete()
{
    QDBusConnection bus = Buses::session();
    if (!bus.isConnected()) {
        return;
    }
    if (!attach(bus) || !bus.registerService(u"org.freedesktop.ScreenSaver"_s)) {
        qWarning("another program already answers requests to keep the screen on");
    }
}

bool ScreenSaverInhibits::attach(QDBusConnection bus)
{
    m_watcher.setConnection(bus);
    // Older KDE apps ask at the second.
    return bus.registerObject(
               u"/org/freedesktop/ScreenSaver"_s, this, QDBusConnection::ExportAdaptors)
        && bus.registerObject(u"/ScreenSaver"_s, this, QDBusConnection::ExportAdaptors);
}

void ScreenSaverInhibits::setActive(bool active)
{
    if (active != m_active) {
        m_active = active;
        Q_EMIT activeChanged();
    }
}

uint ScreenSaverInhibits::inhibit(const QString &sender, const QString &app, const QString &reason)
{
    const QString name = app.left(longestText);
    const auto held = std::count_if(m_holds.cbegin(), m_holds.cend(),
        [&](const Hold &hold) { return hold.sender == sender && hold.app == name; });
    if (held >= mostPerApp) {
        return 0;
    }
    const bool was = isInhibited();
    // Never 0, which is "no cookie" to the portal.
    do {
        ++m_lastCookie;
    } while (m_lastCookie == 0 || m_holds.contains(m_lastCookie));
    m_holds.insert(m_lastCookie, { sender, name });
    if (!sender.isEmpty()) {
        m_watcher.addWatchedService(sender);
    }
    qInfo("screen kept on for %s: %s", qUtf8Printable(name),
        qUtf8Printable(reason.left(longestText)));
    if (!was) {
        Q_EMIT inhibitedChanged();
    }
    return m_lastCookie;
}

void ScreenSaverInhibits::unInhibit(const QString &sender, uint cookie)
{
    const auto it = m_holds.constFind(cookie);
    if (it != m_holds.cend() && it->sender == sender) {
        remove(cookie);
    }
}

void ScreenSaverInhibits::callerLeft(const QString &sender)
{
    const QList<uint> cookies = m_holds.keys();
    for (const uint cookie : cookies) {
        if (m_holds.value(cookie).sender == sender) {
            remove(cookie);
        }
    }
}

void ScreenSaverInhibits::remove(uint cookie)
{
    const Hold hold = m_holds.take(cookie);
    qInfo("screen no longer kept on for %s", qUtf8Printable(hold.app));
    const bool stillHeld = std::any_of(m_holds.cbegin(), m_holds.cend(),
        [&hold](const Hold &other) { return other.sender == hold.sender; });
    if (!stillHeld && !hold.sender.isEmpty()) {
        m_watcher.removeWatchedService(hold.sender);
    }
    if (!isInhibited()) {
        Q_EMIT inhibitedChanged();
    }
}

ScreenSaverAdaptor::ScreenSaverAdaptor(ScreenSaverInhibits *inhibits)
    : QDBusAbstractAdaptor(inhibits)
    , m_inhibits(inhibits)
{
}

uint ScreenSaverAdaptor::Inhibit(
    const QString &appName, const QString &reason, const QDBusMessage &message)
{
    // 0 when refused, as the notification service answers a flood.
    return m_inhibits->inhibit(message.service(), appName, reason);
}

void ScreenSaverAdaptor::UnInhibit(uint cookie, const QDBusMessage &message)
{
    m_inhibits->unInhibit(message.service(), cookie);
}

bool ScreenSaverAdaptor::GetActive()
{
    return m_inhibits->isActive();
}
