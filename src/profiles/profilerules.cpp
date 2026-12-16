// SPDX-License-Identifier: GPL-3.0-or-later
#include "profilerules.h"

#include <algorithm>
#include <utility>

using namespace std::chrono_literals;

namespace {

constexpr int shortestPin = 4;
constexpr int longestPin = 12;
constexpr int triesWithoutWait = 5;
constexpr std::chrono::seconds firstWait = 30s;
constexpr std::chrono::seconds longestWait = 30min;

// The digits a remote has, not every script's.
bool goodPin(const QString &pin)
{
    if (pin.size() < shortestPin || pin.size() > longestPin) {
        return false;
    }
    return std::all_of(pin.cbegin(), pin.cend(),
        [](QChar digit) { return digit >= u'0' && digit <= u'9'; });
}

const Profile *find(const ProfilesState &state, const QString &user)
{
    for (const Profile &profile : state.profiles) {
        if (profile.user == user) {
            return &profile;
        }
    }
    return nullptr;
}

Profile *find(ProfilesState &state, const QString &user)
{
    return const_cast<Profile *>(find(std::as_const(state), user));
}

// Five wrong tries in a row are free. The sixth brings the first wait, and each
// one after it doubles the wait, up to the longest.
std::chrono::seconds waitLeft(WrongTries &tries, const QDateTime &now)
{
    if (tries.count <= triesWithoutWait) {
        return 0s;
    }
    // The clock went back, as it can on a box whose battery is flat: wait once
    // more from now, not until the clock catches up.
    if (now < tries.last) {
        tries.last = now;
    }
    std::chrono::seconds wait = firstWait;
    for (int i = triesWithoutWait + 1; i < tries.count && wait < longestWait; ++i) {
        wait *= 2;
    }
    const std::chrono::seconds passed(tries.last.secsTo(now));
    return std::max(std::min(wait, longestWait) - passed, std::chrono::seconds(0));
}

} // namespace

ProfileRules::ProfileRules(ProfileBox &box, ProfilesState state)
    : m_box(box)
    , m_state(std::move(state))
{
}

bool ProfileRules::parentalControls() const
{
    return std::any_of(m_state.profiles.cbegin(), m_state.profiles.cend(),
        [](const Profile &profile) { return profile.type != UserType::Standard; });
}

bool ProfileRules::canDelete(const QString &user) const
{
    const Profile *profile = find(m_state, user);
    if (!profile) {
        return false;
    }
    return profile->type != UserType::Standard
        || std::any_of(m_state.profiles.cbegin(), m_state.profiles.cend(),
            [&user](const Profile &other) {
                return other.type == UserType::Standard && other.user != user;
            });
}

bool ProfileRules::asksForPin(const QString &user) const
{
    const Profile *profile = find(m_state, user);
    return profile && (profile->pinOn || pinForced(user));
}

bool ProfileRules::pinForced(const QString &user) const
{
    const Profile *profile = find(m_state, user);
    return profile && profile->type != UserType::Restricted
        && (parentalControls() || m_state.requirePin);
}

QString ProfileRules::straightIn() const
{
    if (m_state.profiles.size() != 1 || asksForPin(m_state.profiles.front().user)) {
        return {};
    }
    return m_state.profiles.front().user;
}

bool ProfileRules::needsAdminPin(const QString &user, PrivilegedAction action) const
{
    const Profile *profile = find(m_state, user);
    if (!profile || profile->type != UserType::Standard) {
        return true;
    }
    switch (action) {
    case PrivilegedAction::ResetPin:
    case PrivilegedAction::DeleteUser:
    case PrivilegedAction::TurnGuestOnOrOff:
    case PrivilegedAction::ChangePinSettings:
        return true;
    case PrivilegedAction::MakeUser:
    case PrivilegedAction::InstallApp:
    case PrivilegedAction::RemoveApp:
    case PrivilegedAction::ChangeSensitiveSetting:
        break;
    }
    return parentalControls() || m_state.guardActions;
}

bool ProfileRules::adminPinShared() const
{
    return std::any_of(
        m_state.profiles.cbegin(), m_state.profiles.cend(), [this](const Profile &profile) {
            return profile.sameAsAdminPin && profile.user != m_state.firstUser;
        });
}

bool ProfileRules::warnsAtLogin(const QString &user) const
{
    return !m_state.firstUser.isEmpty() && user == m_state.firstUser && adminPinShared();
}

bool ProfileRules::warnsAfterAdminPin() const
{
    return m_state.firstUser.isEmpty() && adminPinShared();
}

std::chrono::seconds ProfileRules::userWait(const QString &user, const QDateTime &now)
{
    Profile *profile = find(m_state, user);
    return profile ? waitLeft(profile->tries, now) : 0s;
}

std::chrono::seconds ProfileRules::adminWait(const QDateTime &now)
{
    return waitLeft(m_state.adminTries, now);
}

PinResult ProfileRules::setUp(const QString &user, const QString &pin, const QString &adminPin)
{
    if (!m_state.adminPin.isEmpty()) {
        return PinResult::NotAllowed;
    }
    if (!goodPin(pin) || !goodPin(adminPin)) {
        return PinResult::BadPin;
    }
    if (pin == adminPin) {
        return PinResult::SameAsUserPin;
    }
    ProfilesState next;
    next.firstUser = user;
    next.adminPin = m_box.hashPin(adminPin);
    return addUser(std::move(next), user, UserType::Standard, pin);
}

PinResult ProfileRules::logIn(const QString &user, const QString &pin, const QDateTime &now)
{
    Profile *profile = find(m_state, user);
    if (!profile) {
        return PinResult::NotAllowed;
    }
    if (!asksForPin(user)) {
        return PinResult::Done;
    }
    return check(pin, profile->pin, profile->tries, now);
}

PinResult ProfileRules::logInAsAdmin(
    const QString &user, const QString &adminPin, const QDateTime &now)
{
    if (!find(m_state, user)) {
        return PinResult::NotAllowed;
    }
    return checkAdminPin(adminPin, now);
}

PinResult ProfileRules::allow(
    const QString &user, PrivilegedAction action, const QString &adminPin, const QDateTime &now)
{
    return needsAdminPin(user, action) ? checkAdminPin(adminPin, now) : PinResult::Done;
}

PinResult ProfileRules::makeUser(const QString &askedBy, const QString &user, UserType type,
    const QString &pin, const QString &adminPin, const QDateTime &now)
{
    if (!goodPin(pin)) {
        return PinResult::BadPin;
    }
    const bool guestExists = std::any_of(m_state.profiles.cbegin(), m_state.profiles.cend(),
        [](const Profile &profile) { return profile.type == UserType::Guest; });
    if (find(m_state, user) || (type == UserType::Guest && guestExists)) {
        return PinResult::NotAllowed;
    }
    const PrivilegedAction action = type == UserType::Guest ? PrivilegedAction::TurnGuestOnOrOff
                                                            : PrivilegedAction::MakeUser;
    const PinResult allowed = allow(askedBy, action, adminPin, now);
    if (allowed != PinResult::Done) {
        return allowed;
    }
    return addUser(m_state, user, type, pin);
}

PinResult ProfileRules::deleteUser(
    const QString &user, const QString &adminPin, const QDateTime &now)
{
    if (!canDelete(user)) {
        return PinResult::NotAllowed;
    }
    const PinResult allowed = checkAdminPin(adminPin, now);
    if (allowed != PinResult::Done) {
        return allowed;
    }
    ProfilesState before = m_state;
    ProfilesState next = m_state;
    std::erase_if(next.profiles, [&user](const Profile &profile) { return profile.user == user; });
    if (next.firstUser == user) {
        next.firstUser.clear();
    }
    const PinResult saved = save(std::move(next));
    if (saved != PinResult::Done) {
        return saved;
    }
    if (!m_box.deleteUser(user)) {
        save(std::move(before));
        return PinResult::Failed;
    }
    return PinResult::Done;
}

PinResult ProfileRules::changePin(
    const QString &user, const QString &oldPin, const QString &newPin, const QDateTime &now)
{
    Profile *profile = find(m_state, user);
    if (!profile) {
        return PinResult::NotAllowed;
    }
    if (!goodPin(newPin)) {
        return PinResult::BadPin;
    }
    const PinResult known = check(oldPin, profile->pin, profile->tries, now);
    if (known != PinResult::Done) {
        return known;
    }
    ProfilesState next = m_state;
    setPin(*find(next, user), newPin, next.adminPin);
    return save(std::move(next));
}

PinResult ProfileRules::setPinOn(const QString &user, bool on)
{
    if (!find(m_state, user) || (!on && pinForced(user))) {
        return PinResult::NotAllowed;
    }
    ProfilesState next = m_state;
    find(next, user)->pinOn = on;
    return save(std::move(next));
}

PinResult ProfileRules::resetPin(
    const QString &user, const QString &newPin, const QString &adminPin, const QDateTime &now)
{
    if (!find(m_state, user)) {
        return PinResult::NotAllowed;
    }
    if (!goodPin(newPin)) {
        return PinResult::BadPin;
    }
    const PinResult allowed = checkAdminPin(adminPin, now);
    if (allowed != PinResult::Done) {
        return allowed;
    }
    ProfilesState next = m_state;
    setPin(*find(next, user), newPin, next.adminPin);
    return save(std::move(next));
}

PinResult ProfileRules::changeAdminPin(
    const QString &oldPin, const QString &newPin, const QDateTime &now)
{
    if (!goodPin(newPin)) {
        return PinResult::BadPin;
    }
    // Before the users' PINs are looked at: only the admin may learn that one matches.
    const PinResult known = checkAdminPin(oldPin, now);
    if (known != PinResult::Done) {
        return known;
    }
    ProfilesState next = m_state;
    for (Profile &profile : next.profiles) {
        if (m_box.pinMatches(newPin, profile.pin)) {
            return PinResult::SameAsUserPin;
        }
        profile.sameAsAdminPin = false;
    }
    next.adminPin = m_box.hashPin(newPin);
    return save(std::move(next));
}

PinResult ProfileRules::setRequirePin(bool on, const QString &adminPin, const QDateTime &now)
{
    const PinResult allowed = checkAdminPin(adminPin, now);
    if (allowed != PinResult::Done) {
        return allowed;
    }
    ProfilesState next = m_state;
    next.requirePin = on;
    return save(std::move(next));
}

PinResult ProfileRules::setGuardActions(bool on, const QString &adminPin, const QDateTime &now)
{
    const PinResult allowed = checkAdminPin(adminPin, now);
    if (allowed != PinResult::Done) {
        return allowed;
    }
    ProfilesState next = m_state;
    next.guardActions = on;
    return save(std::move(next));
}

// TRIES is the count in m_state that goes with HASH.
PinResult ProfileRules::check(
    const QString &pin, const QByteArray &hash, WrongTries &tries, const QDateTime &now)
{
    if (waitLeft(tries, now) > 0s) {
        return PinResult::MustWait;
    }
    const bool right = m_box.pinMatches(pin, hash);
    if (right && tries.count == 0) {
        return PinResult::Done;
    }
    if (right) {
        tries = {};
    } else {
        ++tries.count;
        tries.last = now;
    }
    // If this fails the count still holds until the next restart.
    m_box.save(m_state);
    return right ? PinResult::Done : PinResult::WrongPin;
}

PinResult ProfileRules::checkAdminPin(const QString &adminPin, const QDateTime &now)
{
    if (adminPin.isEmpty()) {
        return PinResult::AdminPinNeeded;
    }
    return check(adminPin, m_state.adminPin, m_state.adminTries, now);
}

void ProfileRules::setPin(Profile &profile, const QString &pin, const QByteArray &adminPin) const
{
    profile.pin = m_box.hashPin(pin);
    profile.sameAsAdminPin = m_box.pinMatches(pin, adminPin);
    profile.tries = {};
}

PinResult ProfileRules::addUser(
    ProfilesState next, const QString &user, UserType type, const QString &pin)
{
    if (!m_box.makeUser(user, type)) {
        return PinResult::Failed;
    }
    Profile profile;
    profile.user = user;
    profile.type = type;
    setPin(profile, pin, next.adminPin);
    next.profiles.push_back(std::move(profile));
    const PinResult saved = save(std::move(next));
    if (saved != PinResult::Done) {
        m_box.deleteUser(user);
    }
    return saved;
}

PinResult ProfileRules::save(ProfilesState next)
{
    if (!m_box.save(next)) {
        return PinResult::Failed;
    }
    m_state = std::move(next);
    return PinResult::Done;
}
