// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "profilebox.h"

#include <chrono>

enum class PrivilegedAction {
    ResetPin,
    DeleteUser,
    TurnGuestOnOrOff,
    // "Require PIN to log in" and "Admin PIN for privileged actions".
    ChangePinSettings,
    MakeUser,
    InstallApp,
    RemoveApp,
    ChangeSensitiveSetting,
};

enum class PinResult {
    Done,
    // Ask for the admin PIN and try again.
    AdminPinNeeded,
    WrongPin,
    // Too many wrong tries: the PIN wasn't looked at.
    MustWait,
    // Not 4 to 12 digits.
    BadPin,
    // A new admin PIN that a user already has.
    SameAsUserPin,
    NotAllowed,
    // The box couldn't do it. Nothing changed.
    Failed,
};

// Who may do what on the box, and whose PIN is asked for when
// (docs/decisions/0025-user-types-and-pins.md, 0026-guest-user.md). There's no
// administrator account: the admin is whoever knows the admin PIN.
//
// A PIN typed once is only ever checked against one PIN, the user's or the
// admin's, and each has its own count of wrong tries.
//
// The caller makes sure who is asking: changePin() and setPinOn() are for the
// user's own PIN.
class ProfileRules {
public:
    // STATE is what BOX saved last, or empty on a new box.
    ProfileRules(ProfileBox &box, ProfilesState state);

    [[nodiscard]] const ProfilesState &state() const
    {
        return m_state;
    }

    // On while there's a restricted user, or the guest.
    [[nodiscard]] bool parentalControls() const;
    // Not the last standard user, even with the admin PIN.
    [[nodiscard]] bool canDelete(const QString &user) const;
    [[nodiscard]] bool asksForPin(const QString &user) const;
    // The user can't turn their PIN off now.
    [[nodiscard]] bool pinForced(const QString &user) const;
    // Who the box logs in at boot without showing the profile picker, if anyone.
    [[nodiscard]] QString straightIn() const;
    // Anyone who isn't a standard user always needs it.
    [[nodiscard]] bool needsAdminPin(const QString &user, PrivilegedAction action) const;
    // Another user's PIN is the same as the admin PIN. The first user is told at
    // each login; once that user is deleted, whoever gets the admin PIN right is.
    [[nodiscard]] bool warnsAtLogin(const QString &user) const;
    [[nodiscard]] bool warnsAfterAdminPin() const;

    // How long until this PIN can be tried again.
    std::chrono::seconds userWait(const QString &user, const QDateTime &now);
    std::chrono::seconds adminWait(const QDateTime &now);

    // The first user and the admin PIN, once, on a new box.
    PinResult setUp(const QString &user, const QString &pin, const QString &adminPin);

    PinResult logIn(const QString &user, const QString &pin, const QDateTime &now);
    // The picker's "Use admin PIN".
    PinResult logInAsAdmin(const QString &user, const QString &adminPin, const QDateTime &now);

    // May USER do ACTION? For actions done elsewhere, such as installing an app.
    // An empty ADMINPIN means it wasn't asked for yet, here and below.
    PinResult allow(const QString &user, PrivilegedAction action, const QString &adminPin,
        const QDateTime &now);

    // Turning the guest on is making it, and turning it off is deleting it.
    PinResult makeUser(const QString &askedBy, const QString &user, UserType type,
        const QString &pin, const QString &adminPin, const QDateTime &now);
    PinResult deleteUser(const QString &user, const QString &adminPin, const QDateTime &now);

    PinResult changePin(const QString &user, const QString &oldPin, const QString &newPin,
        const QDateTime &now);
    PinResult setPinOn(const QString &user, bool on);
    PinResult resetPin(const QString &user, const QString &newPin, const QString &adminPin,
        const QDateTime &now);
    PinResult changeAdminPin(const QString &oldPin, const QString &newPin, const QDateTime &now);

    PinResult setRequirePin(bool on, const QString &adminPin, const QDateTime &now);
    PinResult setGuardActions(bool on, const QString &adminPin, const QDateTime &now);

private:
    PinResult check(const QString &pin, const QByteArray &hash, WrongTries &tries,
        const QDateTime &now);
    PinResult checkAdminPin(const QString &adminPin, const QDateTime &now);
    void setPin(Profile &profile, const QString &pin, const QByteArray &adminPin) const;
    PinResult addUser(ProfilesState next, const QString &user, UserType type, const QString &pin);
    PinResult save(ProfilesState next);
    [[nodiscard]] bool adminPinShared() const;

    ProfileBox &m_box;
    ProfilesState m_state;
};
