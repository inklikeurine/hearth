// SPDX-License-Identifier: GPL-3.0-or-later
#include "profilerules.h"

#include <QTest>
#include <QTimeZone>

#include <chrono>
#include <memory>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

// Stands in for the box: remembers what it was asked to do, and forgets
// nothing, so a test can restart the rules from what was saved.
class PretendBox : public ProfileBox {
public:
    bool makeUser(const QString &user, UserType /*type*/) override
    {
        if (!works) {
            return false;
        }
        users.append(user);
        return true;
    }
    bool deleteUser(const QString &user) override
    {
        return works && users.removeOne(user);
    }
    [[nodiscard]] QByteArray hashPin(const QString &pin) const override
    {
        // The salt: no two are alike.
        return QByteArray::number(++salts) + ':' + pin.toUtf8();
    }
    [[nodiscard]] bool pinMatches(const QString &pin, const QByteArray &hash) const override
    {
        ++looks;
        return hash.mid(hash.indexOf(':') + 1) == pin.toUtf8();
    }
    bool save(const ProfilesState &state) override
    {
        if (!saves) {
            return false;
        }
        saved = state;
        return true;
    }

    QStringList users;
    ProfilesState saved;
    bool works = true;
    bool saves = true;
    mutable int salts = 0;
    mutable int looks = 0;
};

// Decisions 0025 and 0026. Sam is the first user, Alex another standard user,
// Kit and Robin restricted ones.
class TestProfiles : public QObject {
    Q_OBJECT

    const QString m_sam = u"sam"_s;
    const QString m_alex = u"alex"_s;
    const QString m_kit = u"kit"_s;
    const QString m_robin = u"robin"_s;
    const QString m_guest = u"guest"_s;
    const QString m_samPin = u"1111"_s;
    const QString m_alexPin = u"2222"_s;
    const QString m_kitPin = u"3333"_s;
    const QString m_adminPin = u"987654"_s;
    const QString m_wrong = u"0000"_s;
    const QDateTime m_now = QDateTime(QDate(2026, 12, 15), QTime(20, 0), QTimeZone::UTC);

    std::unique_ptr<PretendBox> m_box;
    std::unique_ptr<ProfileRules> m_rules;

    // Sam and the admin PIN.
    void setUpBox()
    {
        QCOMPARE(m_rules->setUp(m_sam, m_samPin, m_adminPin), PinResult::Done);
    }
    PinResult add(const QString &user, UserType type, const QString &pin)
    {
        return m_rules->makeUser(m_sam, user, type, pin, m_adminPin, m_now);
    }
    // Without the admin PIN.
    PinResult addAs(const QString &askedBy, const QString &user, UserType type, const QString &pin)
    {
        return m_rules->makeUser(askedBy, user, type, pin, QString(), m_now);
    }
    void restart()
    {
        m_rules = std::make_unique<ProfileRules>(*m_box, m_box->saved);
    }

private Q_SLOTS:
    void init()
    {
        m_box = std::make_unique<PretendBox>();
        m_rules = std::make_unique<ProfileRules>(*m_box, ProfilesState());
    }

    void setUpOnce()
    {
        setUpBox();
        QCOMPARE(m_box->users, QStringList { m_sam });
        QVERIFY(!m_rules->parentalControls());
        QCOMPARE(m_rules->setUp(m_alex, m_alexPin, m_adminPin), PinResult::NotAllowed);
        restart();
        QCOMPARE(m_rules->setUp(m_alex, m_alexPin, m_adminPin), PinResult::NotAllowed);
        QCOMPARE(m_box->users, QStringList { m_sam });
    }

    void setUpNeedsTwoDifferentPins()
    {
        QCOMPARE(m_rules->setUp(m_sam, m_samPin, QString()), PinResult::BadPin);
        QCOMPARE(m_rules->setUp(m_sam, QString(), m_adminPin), PinResult::BadPin);
        QCOMPARE(m_rules->setUp(m_sam, m_adminPin, m_adminPin), PinResult::SameAsUserPin);
        QVERIFY(m_box->users.isEmpty());
    }

    void pinsAre4To12Digits_data()
    {
        QTest::addColumn<QString>("pin");
        QTest::addColumn<bool>("good");

        QTest::newRow("3 digits") << u"123"_s << false;
        QTest::newRow("4 digits") << u"1234"_s << true;
        QTest::newRow("12 digits") << u"123456789012"_s << true;
        QTest::newRow("13 digits") << u"1234567890123"_s << false;
        QTest::newRow("a letter") << u"12a4"_s << false;
        QTest::newRow("a space") << u"12 4"_s << false;
        QTest::newRow("Arabic digits") << u"١٢٣٤"_s << false;
    }
    void pinsAre4To12Digits()
    {
        QFETCH(QString, pin);
        QFETCH(bool, good);
        setUpBox();
        const PinResult expected = good ? PinResult::Done : PinResult::BadPin;
        QCOMPARE(add(m_alex, UserType::Standard, pin), expected);
        QCOMPARE(m_rules->changePin(m_sam, m_samPin, pin, m_now), expected);
        QCOMPARE(m_rules->resetPin(m_sam, pin, m_adminPin, m_now), expected);
    }

    void newPinsAreOff()
    {
        setUpBox();
        QVERIFY(!m_rules->asksForPin(m_sam));
        QCOMPARE(m_rules->logIn(m_sam, QString(), m_now), PinResult::Done);
        QCOMPARE(add(m_kit, UserType::Restricted, m_kitPin), PinResult::Done);
        QVERIFY(!m_rules->asksForPin(m_kit));
    }

    void usersTurnTheirPinOnAndOff()
    {
        setUpBox();
        QCOMPARE(m_rules->setPinOn(m_sam, true), PinResult::Done);
        QCOMPARE(m_rules->logIn(m_sam, m_wrong, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->logIn(m_sam, m_samPin, m_now), PinResult::Done);
        QCOMPARE(m_rules->setPinOn(m_sam, false), PinResult::Done);
        QVERIFY(!m_rules->asksForPin(m_sam));
    }

    void parentalControlsForceStandardPins()
    {
        setUpBox();
        QCOMPARE(add(m_alex, UserType::Standard, m_alexPin), PinResult::Done);
        QVERIFY(!m_rules->pinForced(m_alex));
        QCOMPARE(add(m_kit, UserType::Restricted, m_kitPin), PinResult::Done);
        QVERIFY(m_rules->parentalControls());
        for (const QString &user : { m_sam, m_alex }) {
            QVERIFY(m_rules->asksForPin(user));
            QCOMPARE(m_rules->setPinOn(user, false), PinResult::NotAllowed);
        }

        // Off again with the last restricted user.
        QCOMPARE(m_rules->deleteUser(m_kit, m_adminPin, m_now), PinResult::Done);
        QVERIFY(!m_rules->parentalControls());
        QVERIFY(!m_rules->asksForPin(m_alex));
    }

    void restrictedUsersChooseForThemselves()
    {
        setUpBox();
        QCOMPARE(add(m_kit, UserType::Restricted, m_kitPin), PinResult::Done);
        QCOMPARE(m_rules->setRequirePin(true, m_adminPin, m_now), PinResult::Done);
        QVERIFY(!m_rules->asksForPin(m_kit));
        QCOMPARE(m_rules->setPinOn(m_kit, true), PinResult::Done);
        QVERIFY(m_rules->asksForPin(m_kit));
        QCOMPARE(m_rules->setPinOn(m_kit, false), PinResult::Done);
        QVERIFY(!m_rules->asksForPin(m_kit));
    }

    void requirePinToLogIn()
    {
        setUpBox();
        QCOMPARE(m_rules->setRequirePin(true, QString(), m_now), PinResult::AdminPinNeeded);
        QVERIFY(!m_rules->asksForPin(m_sam));
        QCOMPARE(m_rules->setRequirePin(true, m_adminPin, m_now), PinResult::Done);
        QVERIFY(m_rules->asksForPin(m_sam));
        QCOMPARE(m_rules->setPinOn(m_sam, false), PinResult::NotAllowed);
    }

    void guest()
    {
        setUpBox();
        // Always the admin PIN, even with nothing else guarded.
        QCOMPARE(addAs(m_sam, m_guest, UserType::Guest, u"4444"_s), PinResult::AdminPinNeeded);
        QCOMPARE(add(m_guest, UserType::Guest, u"4444"_s), PinResult::Done);
        QCOMPARE(add(u"guest2"_s, UserType::Guest, u"4444"_s), PinResult::NotAllowed);
        // Restricted, but with a standard user's PIN rules.
        QVERIFY(m_rules->parentalControls());
        QVERIFY(m_rules->asksForPin(m_guest));
        QCOMPARE(m_rules->setPinOn(m_guest, false), PinResult::NotAllowed);
        QVERIFY(m_rules->needsAdminPin(m_guest, PrivilegedAction::InstallApp));
        QVERIFY(m_rules->asksForPin(m_sam));
        QCOMPARE(m_rules->logInAsAdmin(m_guest, m_adminPin, m_now), PinResult::Done);
    }

    void whoGoesStraightIn()
    {
        QVERIFY(m_rules->straightIn().isEmpty());
        setUpBox();
        QCOMPARE(m_rules->straightIn(), m_sam);
        QCOMPARE(m_rules->setPinOn(m_sam, true), PinResult::Done);
        QVERIFY(m_rules->straightIn().isEmpty());
        QCOMPARE(m_rules->setPinOn(m_sam, false), PinResult::Done);
        QCOMPARE(add(m_alex, UserType::Standard, m_alexPin), PinResult::Done);
        QVERIFY(m_rules->straightIn().isEmpty());
    }

    void whatNeedsTheAdminPin_data()
    {
        QTest::addColumn<PrivilegedAction>("action");
        QTest::addColumn<bool>("always");

        QTest::newRow("reset a PIN") << PrivilegedAction::ResetPin << true;
        QTest::newRow("delete a user") << PrivilegedAction::DeleteUser << true;
        QTest::newRow("guest on or off") << PrivilegedAction::TurnGuestOnOrOff << true;
        QTest::newRow("PIN settings") << PrivilegedAction::ChangePinSettings << true;
        QTest::newRow("make a user") << PrivilegedAction::MakeUser << false;
        QTest::newRow("install an app") << PrivilegedAction::InstallApp << false;
        QTest::newRow("remove an app") << PrivilegedAction::RemoveApp << false;
        QTest::newRow("sensitive setting") << PrivilegedAction::ChangeSensitiveSetting << false;
    }
    void whatNeedsTheAdminPin()
    {
        QFETCH(PrivilegedAction, action);
        QFETCH(bool, always);
        setUpBox();
        QCOMPARE(m_rules->needsAdminPin(m_sam, action), always);
        QVERIFY(m_rules->needsAdminPin(u"nobody"_s, action));

        QCOMPARE(m_rules->setGuardActions(true, m_adminPin, m_now), PinResult::Done);
        QVERIFY(m_rules->needsAdminPin(m_sam, action));
        QCOMPARE(m_rules->setGuardActions(false, m_adminPin, m_now), PinResult::Done);
        QCOMPARE(m_rules->needsAdminPin(m_sam, action), always);

        QCOMPARE(add(m_kit, UserType::Restricted, m_kitPin), PinResult::Done);
        QVERIFY(m_rules->needsAdminPin(m_sam, action));
        QVERIFY(m_rules->needsAdminPin(m_kit, action));
    }

    void allowingAnAction()
    {
        setUpBox();
        const auto install = PrivilegedAction::InstallApp;
        QCOMPARE(m_rules->allow(m_sam, install, QString(), m_now), PinResult::Done);
        QCOMPARE(add(m_kit, UserType::Restricted, m_kitPin), PinResult::Done);
        QCOMPARE(m_rules->allow(m_kit, install, QString(), m_now), PinResult::AdminPinNeeded);
        QCOMPARE(m_rules->allow(m_kit, install, m_kitPin, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->allow(m_kit, install, m_adminPin, m_now), PinResult::Done);
    }

    void makingUsers()
    {
        setUpBox();
        // The first restricted user needs no admin PIN; after that, everyone does.
        QCOMPARE(addAs(m_sam, m_kit, UserType::Restricted, m_kitPin), PinResult::Done);
        QCOMPARE(addAs(m_sam, m_robin, UserType::Restricted, m_kitPin), PinResult::AdminPinNeeded);
        QCOMPARE(addAs(m_kit, m_robin, UserType::Standard, m_kitPin), PinResult::AdminPinNeeded);
        QCOMPARE(add(m_kit, UserType::Standard, m_kitPin), PinResult::NotAllowed);
        QCOMPARE(m_box->users, QStringList({ m_sam, m_kit }));
    }

    void deletingAUser()
    {
        setUpBox();
        QCOMPARE(add(m_alex, UserType::Standard, m_alexPin), PinResult::Done);
        QCOMPARE(m_rules->deleteUser(m_alex, QString(), m_now), PinResult::AdminPinNeeded);
        QCOMPARE(m_rules->deleteUser(m_alex, m_alexPin, m_now), PinResult::WrongPin);
        QCOMPARE(m_box->users, QStringList({ m_sam, m_alex }));
        QCOMPARE(m_rules->deleteUser(m_alex, m_adminPin, m_now), PinResult::Done);
        QCOMPARE(m_box->users, QStringList { m_sam });
        QCOMPARE(m_rules->logIn(m_alex, m_alexPin, m_now), PinResult::NotAllowed);
    }

    void theLastStandardUserStays()
    {
        setUpBox();
        QCOMPARE(add(m_kit, UserType::Restricted, m_kitPin), PinResult::Done);
        QVERIFY(!m_rules->canDelete(m_sam));
        QCOMPARE(m_rules->deleteUser(m_sam, m_adminPin, m_now), PinResult::NotAllowed);
        QCOMPARE(m_box->users, QStringList({ m_sam, m_kit }));

        // Any standard user will do, not only the first.
        QCOMPARE(add(m_alex, UserType::Standard, m_alexPin), PinResult::Done);
        QCOMPARE(m_rules->deleteUser(m_sam, m_adminPin, m_now), PinResult::Done);
        QVERIFY(!m_rules->canDelete(m_alex));
        QVERIFY(m_rules->canDelete(m_kit));
    }

    void changingYourOwnPin()
    {
        setUpBox();
        // A restricted user can too.
        QCOMPARE(add(m_kit, UserType::Restricted, m_kitPin), PinResult::Done);
        QCOMPARE(m_rules->setPinOn(m_kit, true), PinResult::Done);
        QCOMPARE(m_rules->changePin(m_kit, m_wrong, u"5555"_s, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->changePin(m_kit, m_kitPin, u"5555"_s, m_now), PinResult::Done);
        QCOMPARE(m_rules->logIn(m_kit, m_kitPin, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->logIn(m_kit, u"5555"_s, m_now), PinResult::Done);
    }

    void resettingAPin()
    {
        setUpBox();
        QCOMPARE(m_rules->setPinOn(m_sam, true), PinResult::Done);
        for (int i = 0; i < 6; ++i) {
            QCOMPARE(m_rules->logIn(m_sam, m_wrong, m_now), PinResult::WrongPin);
        }
        QCOMPARE(m_rules->resetPin(m_sam, u"5555"_s, QString(), m_now), PinResult::AdminPinNeeded);
        QCOMPARE(m_rules->resetPin(m_sam, u"5555"_s, m_adminPin, m_now), PinResult::Done);
        // No wait is left over from the old PIN.
        QCOMPARE(m_rules->logIn(m_sam, u"5555"_s, m_now), PinResult::Done);
    }

    // The tile checks the user's PIN, "Use admin PIN" the admin's, never both.
    void onePinIsCheckedAtATime()
    {
        setUpBox();
        QCOMPARE(m_rules->setPinOn(m_sam, true), PinResult::Done);
        m_box->looks = 0;
        QCOMPARE(m_rules->logIn(m_sam, m_adminPin, m_now), PinResult::WrongPin);
        QCOMPARE(m_box->looks, 1);
        QCOMPARE(m_rules->logInAsAdmin(m_sam, m_samPin, m_now), PinResult::WrongPin);
        QCOMPARE(m_box->looks, 2);
        QCOMPARE(m_rules->logInAsAdmin(m_sam, m_adminPin, m_now), PinResult::Done);
        QCOMPARE(m_box->looks, 3);
    }

    void waitsDouble()
    {
        setUpBox();
        QCOMPARE(m_rules->setPinOn(m_sam, true), PinResult::Done);
        for (int i = 0; i < 5; ++i) {
            QCOMPARE(m_rules->logIn(m_sam, m_wrong, m_now), PinResult::WrongPin);
            QCOMPARE(m_rules->userWait(m_sam, m_now), 0s);
        }
        QDateTime time = m_now;
        for (const std::chrono::seconds wait : { 30s, 60s, 120s, 240s, 480s, 960s, 1800s, 1800s }) {
            QCOMPARE(m_rules->logIn(m_sam, m_wrong, time), PinResult::WrongPin);
            QCOMPARE(m_rules->userWait(m_sam, time), wait);
            // Not even the right PIN, and trying doesn't make the wait longer.
            const QDateTime tooSoon = time.addDuration(wait - 1s);
            QCOMPARE(m_rules->logIn(m_sam, m_samPin, tooSoon), PinResult::MustWait);
            QCOMPARE(m_rules->userWait(m_sam, tooSoon), 1s);
            time = time.addDuration(wait);
        }
        QCOMPARE(m_rules->logIn(m_sam, m_samPin, time), PinResult::Done);
        // The right PIN starts the count again.
        QCOMPARE(m_rules->logIn(m_sam, m_wrong, time), PinResult::WrongPin);
        QCOMPARE(m_rules->userWait(m_sam, time), 0s);
    }

    void countsSurviveARestart()
    {
        setUpBox();
        QCOMPARE(m_rules->setPinOn(m_sam, true), PinResult::Done);
        for (int i = 0; i < 6; ++i) {
            QCOMPARE(m_rules->logIn(m_sam, m_wrong, m_now), PinResult::WrongPin);
            restart();
        }
        QCOMPARE(m_rules->logIn(m_sam, m_samPin, m_now), PinResult::MustWait);
    }

    void eachPinHasItsOwnCount()
    {
        setUpBox();
        QCOMPARE(add(m_alex, UserType::Standard, m_alexPin), PinResult::Done);
        QCOMPARE(m_rules->setRequirePin(true, m_adminPin, m_now), PinResult::Done);
        for (int i = 0; i < 6; ++i) {
            QCOMPARE(m_rules->logIn(m_sam, m_wrong, m_now), PinResult::WrongPin);
        }
        QCOMPARE(m_rules->userWait(m_sam, m_now), 30s);
        QCOMPARE(m_rules->userWait(m_alex, m_now), 0s);
        QCOMPARE(m_rules->adminWait(m_now), 0s);
        // The admin PIN still opens Sam's profile.
        QCOMPARE(m_rules->logInAsAdmin(m_sam, m_adminPin, m_now), PinResult::Done);
    }

    // From any profile's tile and from any prompt.
    void adminTriesShareOneCount()
    {
        setUpBox();
        QCOMPARE(add(m_alex, UserType::Standard, m_alexPin), PinResult::Done);
        QCOMPARE(m_rules->logInAsAdmin(m_sam, m_wrong, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->logInAsAdmin(m_alex, m_wrong, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->deleteUser(m_alex, m_wrong, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->changeAdminPin(m_wrong, u"5555"_s, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->setGuardActions(true, m_wrong, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->adminWait(m_now), 0s);
        QCOMPARE(m_rules->resetPin(m_alex, u"5555"_s, m_wrong, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->adminWait(m_now), 30s);
        QCOMPARE(m_rules->logInAsAdmin(m_sam, m_adminPin, m_now), PinResult::MustWait);
        QCOMPARE(m_rules->userWait(m_sam, m_now), 0s);
    }

    // A box with a flat battery can start years in the past.
    void theClockGoingBackDoesntLockAnyoneOut()
    {
        setUpBox();
        QCOMPARE(m_rules->setPinOn(m_sam, true), PinResult::Done);
        for (int i = 0; i < 6; ++i) {
            QCOMPARE(m_rules->logIn(m_sam, m_wrong, m_now), PinResult::WrongPin);
        }
        const QDateTime past = m_now.addYears(-10);
        QCOMPARE(m_rules->userWait(m_sam, past), 30s);
        QCOMPARE(m_rules->logIn(m_sam, m_samPin, past.addSecs(30)), PinResult::Done);
    }

    void theFirstUserIsWarnedOfAMatch()
    {
        setUpBox();
        // Whoever picks the admin's PIN isn't told.
        QCOMPARE(add(m_alex, UserType::Standard, m_adminPin), PinResult::Done);
        QVERIFY(m_rules->warnsAtLogin(m_sam));
        QVERIFY(!m_rules->warnsAtLogin(m_alex));
        QVERIFY(!m_rules->warnsAfterAdminPin());
        restart();
        QVERIFY(m_rules->warnsAtLogin(m_sam));

        // Gone once the user's PIN changes, back when it matches again.
        QCOMPARE(m_rules->changePin(m_alex, m_adminPin, m_alexPin, m_now), PinResult::Done);
        QVERIFY(!m_rules->warnsAtLogin(m_sam));
        QCOMPARE(m_rules->changePin(m_alex, m_alexPin, m_adminPin, m_now), PinResult::Done);
        QVERIFY(m_rules->warnsAtLogin(m_sam));

        // Gone once the admin PIN changes.
        QCOMPARE(m_rules->changeAdminPin(m_adminPin, u"5555"_s, m_now), PinResult::Done);
        QVERIFY(!m_rules->warnsAtLogin(m_sam));
    }

    void noWarningAboutTheFirstUsersOwnPin()
    {
        setUpBox();
        QCOMPARE(m_rules->changePin(m_sam, m_samPin, m_adminPin, m_now), PinResult::Done);
        QVERIFY(!m_rules->warnsAtLogin(m_sam));
    }

    void theAdminIsWarnedOnceTheFirstUserIsGone()
    {
        setUpBox();
        QCOMPARE(add(m_alex, UserType::Standard, m_adminPin), PinResult::Done);
        QCOMPARE(m_rules->deleteUser(m_sam, m_adminPin, m_now), PinResult::Done);
        QVERIFY(m_rules->warnsAfterAdminPin());
        QVERIFY(!m_rules->warnsAtLogin(m_alex));
        // A new user with the old name isn't the first user.
        QCOMPARE(addAs(m_alex, m_sam, UserType::Standard, m_samPin), PinResult::Done);
        QVERIFY(!m_rules->warnsAtLogin(m_sam));
        QVERIFY(m_rules->warnsAfterAdminPin());
    }

    void changingTheAdminPin()
    {
        setUpBox();
        // A match is only told to someone who knows the admin PIN.
        QCOMPARE(m_rules->changeAdminPin(m_wrong, m_samPin, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->changeAdminPin(m_adminPin, m_samPin, m_now), PinResult::SameAsUserPin);
        QCOMPARE(m_rules->changeAdminPin(m_adminPin, u"123"_s, m_now), PinResult::BadPin);
        QCOMPARE(m_rules->changeAdminPin(m_adminPin, u"5555"_s, m_now), PinResult::Done);
        QCOMPARE(m_rules->logInAsAdmin(m_sam, m_adminPin, m_now), PinResult::WrongPin);
        QCOMPARE(m_rules->logInAsAdmin(m_sam, u"5555"_s, m_now), PinResult::Done);
    }

    void aBoxThatCantDoItChangesNothing()
    {
        setUpBox();
        QCOMPARE(add(m_alex, UserType::Standard, m_alexPin), PinResult::Done);
        const QStringList both { m_sam, m_alex };
        m_box->works = false;
        QCOMPARE(add(m_kit, UserType::Restricted, m_kitPin), PinResult::Failed);
        QCOMPARE(m_rules->deleteUser(m_alex, m_adminPin, m_now), PinResult::Failed);
        // Alex is still there, after a restart too.
        QVERIFY(m_rules->canDelete(m_alex));
        restart();
        QVERIFY(m_rules->canDelete(m_alex));

        m_box->works = true;
        m_box->saves = false;
        QCOMPARE(add(m_kit, UserType::Restricted, m_kitPin), PinResult::Failed);
        QCOMPARE(m_rules->deleteUser(m_alex, m_adminPin, m_now), PinResult::Failed);
        QCOMPARE(m_box->users, both);
        QVERIFY(!m_rules->parentalControls());
        QCOMPARE(m_rules->setPinOn(m_sam, true), PinResult::Failed);
        QVERIFY(!m_rules->asksForPin(m_sam));
    }

    void wrongTriesCountEvenWhenTheyCantBeSaved()
    {
        setUpBox();
        m_box->saves = false;
        for (int i = 0; i < 6; ++i) {
            QCOMPARE(m_rules->logInAsAdmin(m_sam, m_wrong, m_now), PinResult::WrongPin);
        }
        QCOMPARE(m_rules->logInAsAdmin(m_sam, m_adminPin, m_now), PinResult::MustWait);
    }
};

QTEST_GUILESS_MAIN(TestProfiles)
#include "tst_profiles.moc"
