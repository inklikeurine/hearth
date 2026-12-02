// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// What a failure screen says: what went wrong in one sentence, what still
// works, what to do next, and where the code's help page is.
struct FailureText {
    Q_GADGET
    QML_VALUE_TYPE(failureText)
    Q_PROPERTY(QString code MEMBER code)
    Q_PROPERTY(QString what MEMBER what)
    Q_PROPERTY(QString works MEMBER works)
    Q_PROPERTY(QString next MEMBER next)
    Q_PROPERTY(QUrl help MEMBER help)

public:
    QString code;
    QString what;
    QString works;
    QString next;
    QUrl help;
};

// Every error code the shell has. A code is HEARTH-AREA-NUMBER; a number is never
// used again for something else. Adding one means adding it to docs/error-codes.md
// too, where its help page starts; a test compares the two.
class Failures : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // SUBJECT is what it happened to, such as an app's name. It stays on screen:
    // the help address carries the code and what the box is, as details() says
    // it, but never the subject. ROOT is where /etc and /sys are, for tests.
    Q_INVOKABLE static FailureText describe(const QString &code, const QString &subject = { },
        const QString &root = QStringLiteral("/"));
    static QStringList codes();
    // The bottom line, for support: Hearth's version, the OS image's build when
    // there is one, the graphics chips and the memory.
    Q_INVOKABLE static QString details(const QString &root = QStringLiteral("/"));
};
