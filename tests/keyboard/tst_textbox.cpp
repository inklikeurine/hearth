// SPDX-License-Identifier: GPL-3.0-or-later
#include "textbox.h"

#include <QTest>

using namespace Qt::StringLiterals;
using Change = TextBox::Change;

namespace {

constexpr uint32_t normal = 0;
constexpr uint32_t email = 6;
constexpr uint32_t password = 8;

// As labwc sends a text box: first that there is one, then what it's like, each
// with where its cursor is.
void focusBox(TextBox &box, uint32_t purpose = normal)
{
    box.activate();
    QCOMPARE(box.done(), Change::None);
    QCOMPARE(box.cursor(false), Change::None);
    box.contentType(0, purpose);
    QCOMPARE(box.done(), Change::None);
    QCOMPARE(box.cursor(true), Change::Focused);
}

} // namespace

class TestTextBox : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void kinds_data()
    {
        QTest::addColumn<uint>("hints");
        QTest::addColumn<uint>("purpose");
        QTest::addColumn<FieldKind>("kind");
        QTest::addColumn<bool>("sensitive");
        QTest::newRow("normal") << 0U << 0U << FieldKind::Text << false;
        QTest::newRow("alpha") << 0U << 1U << FieldKind::Text << false;
        QTest::newRow("digits") << 0U << 2U << FieldKind::Digits << false;
        QTest::newRow("number") << 0U << 3U << FieldKind::Number << false;
        QTest::newRow("phone") << 0U << 4U << FieldKind::Phone << false;
        QTest::newRow("url") << 0U << 5U << FieldKind::Url << false;
        QTest::newRow("email") << 0U << 6U << FieldKind::Email << false;
        QTest::newRow("password") << 0xc0U << 8U << FieldKind::Password << true;
        QTest::newRow("password, no hints") << 0U << 8U << FieldKind::Password << true;
        QTest::newRow("PIN") << 0U << 9U << FieldKind::Digits << true;
        QTest::newRow("hidden text") << 0x40U << 0U << FieldKind::Password << true;
        QTest::newRow("sensitive") << 0x80U << 0U << FieldKind::Text << true;
        QTest::newRow("date") << 0U << 10U << FieldKind::Text << false;
        QTest::newRow("from a newer protocol") << 0U << 99U << FieldKind::Text << false;
    }
    void kinds()
    {
        QFETCH(uint, hints);
        QFETCH(uint, purpose);
        QFETCH(FieldKind, kind);
        QFETCH(bool, sensitive);
        TextBox box;
        box.activate();
        box.contentType(hints, purpose);
        QCOMPARE(box.done(), Change::Focused);
        QCOMPARE(box.cursor(true), Change::None);
        QCOMPARE(box.content().kind(), kind);
        QCOMPARE(box.content().isSensitive(), sensitive);
    }

    void aBoxThatDescribesItselfCounts()
    {
        TextBox box;
        QVERIFY(!box.isFocused());
        focusBox(box);
        QVERIFY(box.isFocused());
        box.deactivate();
        QCOMPARE(box.done(), Change::Unfocused);
        QVERIFY(!box.isFocused());
    }

    // Qt does this for windows with no text box.
    void switchedOnWithNothingDescribedDoesNot()
    {
        TextBox box;
        box.activate();
        QCOMPARE(box.done(), Change::None);
        QCOMPARE(box.cursor(false), Change::None);
        QCOMPARE(box.done(), Change::None);
        QVERIFY(!box.isFocused());
        box.deactivate();
        QCOMPARE(box.done(), Change::None);
    }

    // And then, when a text box in that window takes focus, only its cursor shows.
    void aCursorIsADescriptionToo()
    {
        TextBox box;
        box.activate();
        QCOMPARE(box.done(), Change::None);
        QCOMPARE(box.cursor(false), Change::None);
        QCOMPARE(box.cursor(true), Change::Focused);
        QVERIFY(box.isFocused());
        QCOMPARE(box.done(), Change::None);
        QCOMPARE(box.cursor(true), Change::None);
        // Focus left the box; Qt never says it's switched off.
        QCOMPARE(box.cursor(false), Change::Unfocused);
        QCOMPARE(box.cursor(true), Change::Focused);
    }

    void aDescribedBoxGoesWithItsCursorToo()
    {
        TextBox box;
        focusBox(box);
        QCOMPARE(box.cursor(true), Change::None);
        QCOMPARE(box.cursor(false), Change::Unfocused);
    }

    // Qt describes a focused button as it does an empty text box: Hearth's own
    // failure screen does this.
    void aDescriptionWithNoCursorDoesNot()
    {
        TextBox box;
        box.activate();
        box.contentType(7, normal);
        QCOMPARE(box.done(), Change::Focused);
        QCOMPARE(box.cursor(false), Change::Unfocused);
        box.contentType(7, normal);
        QCOMPARE(box.done(), Change::None);
        QVERIFY(!box.isFocused());
    }

    // As Firefox does when a page focuses a box itself.
    void textIsEnoughBeforeTheCursorShows()
    {
        TextBox box;
        box.activate();
        QCOMPARE(box.done(), Change::None);
        QCOMPARE(box.cursor(false), Change::None);
        box.surroundingText("", 0, 0);
        box.contentType(0, normal);
        QCOMPARE(box.done(), Change::Focused);
        QCOMPARE(box.cursor(false), Change::None);
        QCOMPARE(box.cursor(true), Change::None);
        // From now on the cursor decides.
        QCOMPARE(box.cursor(false), Change::Unfocused);
        box.surroundingText("", 0, 0);
        QCOMPARE(box.done(), Change::None);
        QVERIFY(!box.isFocused());
    }

    // A compositor that says nothing about cursors.
    void aDescriptionIsEnoughWithNoWordOnCursors()
    {
        TextBox box;
        box.activate();
        box.contentType(0, email);
        QCOMPARE(box.done(), Change::Focused);
        box.contentType(0, email);
        QCOMPARE(box.done(), Change::None);
        QVERIFY(box.isFocused());
    }

    void theNextBoxIsAnother()
    {
        TextBox box;
        focusBox(box, email);
        QCOMPARE(box.content().kind(), FieldKind::Email);
        box.deactivate();
        QCOMPARE(box.done(), Change::Unfocused);
        QVERIFY(!box.isFocused());
        focusBox(box);
        // Nothing left over from the last one.
        QCOMPARE(box.content().kind(), FieldKind::Text);
    }

    // Some apps move focus without a word between.
    void switchedOnAgainIsAnotherBox()
    {
        TextBox box;
        focusBox(box);
        box.activate();
        box.contentType(0, normal);
        QCOMPARE(box.done(), Change::Focused);
        QCOMPARE(box.cursor(true), Change::None);
    }

    void anotherKindIsAnotherBox()
    {
        TextBox box;
        focusBox(box);
        box.contentType(0, normal);
        QCOMPARE(box.done(), Change::None);
        QCOMPARE(box.cursor(true), Change::None);
        box.contentType(0xc0, password);
        QCOMPARE(box.done(), Change::Focused);
        QCOMPARE(box.content().kind(), FieldKind::Password);
    }

    void movesTheCursorByWholeCharacters()
    {
        TextBox box;
        focusBox(box);
        box.surroundingText(u"é😀z"_s.toUtf8(), 6, 6);
        QCOMPARE(box.done(), Change::None);
        box.moveCursor(-1);
        QCOMPARE(box.textBefore(), u"é"_s);
        QCOMPARE(box.textAfter(), u"😀z"_s);
        QCOMPARE(box.lengthAfter(), 2);
        box.moveCursor(1);
        QCOMPARE(box.textBefore(), u"é😀"_s);
        QCOMPARE(box.textAfter(), u"z"_s);
        box.moveCursor(1);
        // The end.
        box.moveCursor(1);
        QCOMPARE(box.textBefore(), u"é😀z"_s);
        QCOMPARE(box.lengthAfter(), 0);
        QCOMPARE(box.length(), 3);
    }

    void stopsAtTheStart()
    {
        TextBox box;
        focusBox(box);
        box.typed(u"a"_s);
        box.moveCursor(-1);
        box.moveCursor(-1);
        box.takeBefore();
        QCOMPARE(box.textBefore(), QString());
        QCOMPARE(box.textAfter(), u"a"_s);
        QCOMPARE(box.length(), 1);
    }

    void showsTheAppsTextAndWhatsTyped()
    {
        TextBox box;
        focusBox(box);
        // The cursor counts bytes: "é" takes two.
        box.surroundingText(u"héllo world"_s.toUtf8(), 6, 6);
        QCOMPARE(box.done(), Change::None);
        QCOMPARE(box.textBefore(), u"héllo"_s);
        QCOMPARE(box.textAfter(), u" world"_s);
        QCOMPARE(box.length(), 11);
        box.typed(u"!😀"_s);
        QCOMPARE(box.textBefore(), u"héllo!😀"_s);
        QCOMPARE(box.length(), 13);
        box.takeBefore();
        QCOMPARE(box.textBefore(), u"héllo!"_s);
        box.takeBefore();
        QCOMPARE(box.textBefore(), u"héllo"_s);
        QCOMPARE(box.length(), 11);
    }

    void startsEmptyWhenTheAppSaysNothing()
    {
        TextBox box;
        focusBox(box);
        QCOMPARE(box.textBefore(), QString());
        box.typed(u"ab"_s);
        QCOMPARE(box.textBefore(), u"ab"_s);
        QCOMPARE(box.textAfter(), QString());
        QCOMPARE(box.length(), 2);
    }

    void forgetsTheTextWhenTheBoxGoes()
    {
        TextBox box;
        focusBox(box);
        box.surroundingText("abc", 1, 1);
        QCOMPARE(box.done(), Change::None);
        box.deactivate();
        QCOMPARE(box.done(), Change::Unfocused);
        QCOMPARE(box.textBefore(), QString());
        QCOMPARE(box.textAfter(), QString());
        QCOMPARE(box.length(), 0);
        focusBox(box);
        QCOMPARE(box.textBefore(), QString());
        QCOMPARE(box.length(), 0);
    }

    void keepsOnlyAPasswordsLength()
    {
        TextBox box;
        focusBox(box, password);
        box.surroundingText("secret", 3, 3);
        QCOMPARE(box.done(), Change::None);
        QCOMPARE(box.textBefore(), QString());
        QCOMPARE(box.textAfter(), QString());
        QCOMPARE(box.length(), 6);
        box.typed(u"x"_s);
        QCOMPARE(box.textBefore(), QString());
        QCOMPARE(box.length(), 7);
        box.takeBefore();
        QCOMPARE(box.length(), 6);
    }

    void aPasswordSaidInTheSameBreathKeepsNoText()
    {
        TextBox box;
        box.activate();
        box.surroundingText("secret", 6, 6);
        box.contentType(0, password);
        QCOMPARE(box.done(), Change::Focused);
        QCOMPARE(box.textBefore(), QString());
        QCOMPARE(box.length(), 6);
    }

    void countsAPasswordsCharactersAroundTheCursor()
    {
        TextBox box;
        focusBox(box, password);
        box.surroundingText("secret", 6, 6);
        QCOMPARE(box.done(), Change::None);
        box.moveCursor(-1);
        QCOMPARE(box.lengthAfter(), 1);
        QCOMPARE(box.length(), 6);
        QCOMPARE(box.textAfter(), QString());
    }

    void keepsToTheAppsWord()
    {
        TextBox box;
        focusBox(box);
        box.typed(u"é"_s);
        box.surroundingText("ab", 2, 2);
        QCOMPARE(box.done(), Change::None);
        QCOMPARE(box.textBefore(), u"ab"_s);
        // A cursor past the end, or text cut in the middle of a character.
        box.surroundingText("ab", 99, 99);
        QCOMPARE(box.done(), Change::None);
        QCOMPARE(box.textBefore(), u"ab"_s);
        box.surroundingText("\xa9z", 1, 1);
        QCOMPARE(box.done(), Change::None);
        box.takeBefore();
        QCOMPARE(box.length(), 1);
    }

    // Delete takes all that's selected, and an arrow goes to one of its ends:
    // only the app knows what's left.
    void waitsForTheAppsWordOnWhatIsSelected()
    {
        TextBox box;
        focusBox(box);
        box.surroundingText("hello", 5, 0);
        QCOMPARE(box.done(), Change::None);
        box.takeBefore();
        QCOMPARE(box.textBefore(), u"hello"_s);
        box.surroundingText("hello", 5, 0);
        QCOMPARE(box.done(), Change::None);
        box.moveCursor(-1);
        QCOMPARE(box.textBefore(), u"hello"_s);
    }
};

QTEST_GUILESS_MAIN(TestTextBox)
#include "tst_textbox.moc"
