// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "fieldkind.h"

#include <QByteArray>
#include <QString>

// The text box that has focus, from what the compositor sends: changes piece by
// piece, then "done".
//
// Only a box that describes itself counts, and apps differ in what they say:
// - Qt switches text input on for windows with no text box. A focused button gets
//   the same kind as an empty text box, but a cursor of no size (Hearth's failure
//   screen does this). When a Qt box takes focus later than its window, its cursor
//   is all that's heard of it: the compositor ignores the rest after that first,
//   empty switching on. And Qt doesn't switch off when focus leaves the box: the
//   cursor goes.
// - Firefox always sends the box's text, but a box a page focuses itself starts
//   with a cursor of no size.
// So: once a box has shown a cursor, it lasts as long as the cursor. Before that,
// its text is enough, and its kind is enough only when the compositor says
// nothing about cursors.
//
// The box's text is kept in memory while it has focus, for the line above the
// keys, and dropped when focus goes. A password box's text is never kept: only
// how many characters it has. Nor is the text of a box that never said what it
// is: it might be a password box, as a Qt 6.11 box is heard of only by its
// cursor.
class TextBox {
public:
    enum class Change {
        None,
        // A box took focus, or focus moved to another one.
        Focused,
        Unfocused,
    };

    void activate();
    void deactivate();
    // The text around the cursor; the cursor and the other end of the selection
    // are counted in bytes.
    void surroundingText(const QByteArray &text, qsizetype cursor, qsizetype anchor);
    void contentType(uint32_t hints, uint32_t purpose);
    [[nodiscard]] Change done();
    // Whether the app shows a cursor. Takes effect at once.
    [[nodiscard]] Change cursor(bool present);

    // An app's text box has focus.
    [[nodiscard]] bool isFocused() const
    {
        if (!m_active) {
            return false;
        }
        if (m_cursorSeen) {
            return m_cursor;
        }
        return m_sentText || (m_sentKind && !m_cursorKnown);
    }
    [[nodiscard]] ContentType content() const
    {
        return m_content;
    }
    // A password box, or one that never said what it is: its text isn't kept.
    [[nodiscard]] bool isSensitive() const
    {
        return !m_sentKind || m_content.isSensitive();
    }

    // The text either side of the cursor: empty in a sensitive box, and empty
    // until the app or the keyboard says otherwise.
    [[nodiscard]] QString textBefore() const
    {
        return m_before;
    }
    [[nodiscard]] QString textAfter() const
    {
        return m_after;
    }
    // How many characters the box holds, as far as is known.
    [[nodiscard]] int length() const
    {
        return m_countBefore + m_countAfter;
    }
    [[nodiscard]] int lengthAfter() const
    {
        return m_countAfter;
    }

    // The keyboard typed this, deleted one character, or moved the cursor one
    // step, back (-1) or on (1): the app's own word on it can come later than the
    // next key, or not at all.
    void typed(const QString &text);
    void takeBefore();
    void moveCursor(int step);

private:
    bool m_active = false;
    // What the box said about itself since it was switched on.
    bool m_sentText = false;
    bool m_sentKind = false;
    bool m_cursor = false;
    // The compositor said something about the cursor.
    bool m_cursorKnown = false;
    // The box showed a cursor.
    bool m_cursorSeen = false;
    ContentType m_content;
    int m_countBefore = 0;
    int m_countAfter = 0;
    QString m_before;
    QString m_after;
    bool m_selection = false;

    // Drops the text itself if the box is sensitive.
    void forgetSecrets();

    struct Pending {
        bool activated = false;
        bool deactivated = false;
        bool surrounding = false;
        bool content = false;
        ContentType type;
        int countBefore = 0;
        int countAfter = 0;
        QString before;
        QString after;
        bool selection = false;
    } m_pending;
};
