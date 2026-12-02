// SPDX-License-Identifier: GPL-3.0-or-later
#include "buses.h"

#include <QFile>

namespace Buses {

bool isTestSession(const QString &sessionDev, bool inContainer)
{
    // Unless told it's a real one, it isn't.
    return sessionDev != QLatin1String("0") || inContainer;
}

bool isTestSession()
{
    return isTestSession(qEnvironmentVariable("HEARTH_SESSION_DEV"),
        QFile::exists(QStringLiteral("/run/.containerenv")));
}

QDBusConnection session()
{
    if (!isTestSession()) {
        return QDBusConnection::sessionBus();
    }
    // Named outright, never found in DBUS_SESSION_BUS_ADDRESS: that may be the
    // desktop's.
    const QString address = qEnvironmentVariable("HEARTH_TEST_BUS");
    return address.isEmpty()
        ? QDBusConnection(QStringLiteral("none"))
        : QDBusConnection::connectToBus(address, QStringLiteral("hearth-test"));
}

QDBusConnection system()
{
    return isTestSession() ? QDBusConnection(QStringLiteral("none")) : QDBusConnection::systemBus();
}

} // namespace Buses
