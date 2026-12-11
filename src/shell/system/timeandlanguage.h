// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

// The Time and language page's side of the system: the time zone through
// systemd's timedated, and the language and region (how dates and numbers are
// written) through its localed, both box-wide. Changing them is allowed for the
// hearth-admin group (/usr/share/polkit-1/rules.d/50-hearth-settings.rules).
class TimeAndLanguage : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // Such as Europe/London.
    Q_PROPERTY(QString timeZone READ timeZone NOTIFY changed)
    // Every one in a continent or an ocean, and UTC.
    Q_PROPERTY(QStringList timeZones READ timeZones NOTIFY changed)
    // Locales, such as en_GB.UTF-8: the language's, and the region's.
    Q_PROPERTY(QString language READ language NOTIFY changed)
    Q_PROPERTY(QString region READ region NOTIFY changed)
    // Every locale installed, UTF-8 only.
    Q_PROPERTY(QStringList locales READ locales NOTIFY changed)
    // Each of them by localeName(), in the same order.
    Q_PROPERTY(QStringList localeNames READ localeNames NOTIFY changed)

public:
    explicit TimeAndLanguage(QObject *parent = nullptr);
    // LOCALECTL lists the locales; for tests.
    TimeAndLanguage(
        const QDBusConnection &bus, const QString &localectl, QObject *parent = nullptr);

    [[nodiscard]] QString timeZone() const
    {
        return m_timeZone;
    }
    [[nodiscard]] QStringList timeZones() const
    {
        return m_timeZones;
    }
    [[nodiscard]] QString language() const;
    [[nodiscard]] QString region() const;
    [[nodiscard]] QStringList locales() const
    {
        return m_locales;
    }
    [[nodiscard]] QStringList localeNames() const;

    // A locale's name in its own language, such as "English (United Kingdom)".
    static QString localeName(const QString &locale);
    Q_INVOKABLE void setTimeZone(const QString &zone);
    // Changes take effect at the next start of Hearth.
    Q_INVOKABLE void setLanguage(const QString &locale);
    Q_INVOKABLE void setRegion(const QString &locale);

Q_SIGNALS:
    void changed();
    // WHAT: timeZone, language or region. REASON is for the log.
    void failed(const QString &what, const QString &reason);

private:
    void ask();
    void setLocale(const QString &what, const QStringList &locale);
    [[nodiscard]] QString variable(const QString &name) const;

    QDBusConnection m_bus;
    QString m_timeZone;
    QStringList m_timeZones;
    // As localed keeps it: LANG=…, LC_TIME=…
    QStringList m_locale;
    QStringList m_locales;
};
