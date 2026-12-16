// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>

#include <vector>

// The guest is always restricted, but its PIN follows the standard users' rules.
enum class UserType { Standard, Restricted, Guest };

// Wrong tries in a row at one PIN.
struct WrongTries {
    int count = 0;
    QDateTime last;
};

struct Profile {
    // The Unix user's name.
    QString user;
    UserType type = UserType::Standard;
    // As ProfileBox::hashPin() made it.
    QByteArray pin;
    // The user's own choice. ProfileRules::asksForPin() says whether it counts.
    bool pinOn = false;
    bool sameAsAdminPin = false;
    WrongTries tries;
};

// Everything that has to survive a restart. The guest is in the list only while
// it's turned on.
struct ProfilesState {
    std::vector<Profile> profiles;
    // Made at setup. Empty once that user is deleted.
    QString firstUser;
    QByteArray adminPin;
    WrongTries adminTries;
    // "Require PIN to log in".
    bool requirePin = false;
    // "Admin PIN for privileged actions".
    bool guardActions = false;
};

// What the rules need done to the box itself. Tests use a pretend one.
class ProfileBox {
public:
    virtual ~ProfileBox() = default;

    // The Unix user and everything that comes with it. False if it didn't work.
    virtual bool makeUser(const QString &user, UserType type) = 0;
    // Ends everything the user runs first. False if it didn't work.
    virtual bool deleteUser(const QString &user) = 0;
    // A slow hash with its own random salt, so equal PINs look different.
    [[nodiscard]] virtual QByteArray hashPin(const QString &pin) const = 0;
    [[nodiscard]] virtual bool pinMatches(const QString &pin, const QByteArray &hash) const = 0;
    // All or nothing: false leaves what was saved before.
    virtual bool save(const ProfilesState &state) = 0;
};
