// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QHash>
#include <QQmlParserStatus>
#include <QtQml/qqmlregistration.h>

// Apps that ask over the session bus for the screen to stay on, as video
// players do (https://specifications.freedesktop.org/idle-inhibit/latest/).
// Flatpak apps ask the desktop portal, which passes it on to here. An app's
// request lasts until it lets go or leaves the bus.
class ScreenSaverInhibits : public QObject, public QQmlParserStatus {
    Q_OBJECT
    QML_ELEMENT
    Q_INTERFACES(QQmlParserStatus)
    // An app wants the screen on.
    Q_PROPERTY(bool inhibited READ isInhibited NOTIFY inhibitedChanged)
    // The screensaver shows, for apps that ask.
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)

public:
    explicit ScreenSaverInhibits(QObject *parent = nullptr);

    void classBegin() override { }
    void componentComplete() override;
    // Answers apps on this connection.
    bool attach(QDBusConnection bus);

    [[nodiscard]] bool isInhibited() const
    {
        return !m_holds.isEmpty();
    }
    [[nodiscard]] bool isActive() const
    {
        return m_active;
    }
    void setActive(bool active);

    // SENDER is the app's name on the bus. Returns the cookie that lets go, or 0
    // when the app holds too many already.
    uint inhibit(const QString &sender, const QString &app, const QString &reason);
    // An app can only let go of its own.
    void unInhibit(const QString &sender, uint cookie);
    void callerLeft(const QString &sender);

Q_SIGNALS:
    void inhibitedChanged();
    void activeChanged();

private:
    struct Hold {
        QString sender;
        QString app;
    };

    void remove(uint cookie);

    QHash<uint, Hold> m_holds;
    uint m_lastCookie = 0;
    bool m_active = false;
    QDBusServiceWatcher m_watcher;
};

// How apps reach it. The names are the specification's; GetActive and
// ActiveChanged are for the desktop portal.
class ScreenSaverAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.ScreenSaver")

public:
    explicit ScreenSaverAdaptor(ScreenSaverInhibits *inhibits);

Q_SIGNALS:
    void ActiveChanged(bool active);

public Q_SLOTS:
    uint Inhibit(const QString &appName, const QString &reason, const QDBusMessage &message);
    void UnInhibit(uint cookie, const QDBusMessage &message);
    bool GetActive();

private:
    ScreenSaverInhibits *m_inhibits;
};
