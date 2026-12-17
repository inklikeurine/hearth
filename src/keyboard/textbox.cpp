// SPDX-License-Identifier: GPL-3.0-or-later
#include "textbox.h"

#include <algorithm>
#include <utility>

namespace {

int countCharacters(QByteArrayView text)
{
    // Each has one byte that doesn't continue another.
    return int(std::count_if(text.begin(), text.end(),
        [](char byte) { return (static_cast<uchar>(byte) & 0xc0U) != 0x80U; }));
}

// A character outside the Basic Multilingual Plane is two UTF-16 units.
int lastCharacterSize(const QString &text)
{
    const bool pair = text.size() > 1 && text.back().isLowSurrogate()
        && text.at(text.size() - 2).isHighSurrogate();
    return pair ? 2 : 1;
}
int firstCharacterSize(const QString &text)
{
    const bool pair
        = text.size() > 1 && text.front().isHighSurrogate() && text.at(1).isLowSurrogate();
    return pair ? 2 : 1;
}

} // namespace

void TextBox::activate()
{
    // What follows describes the new box.
    m_pending = Pending();
    m_pending.activated = true;
}

void TextBox::deactivate()
{
    m_pending = Pending();
    m_pending.deactivated = true;
}

void TextBox::surroundingText(const QByteArray &text, qsizetype cursor, qsizetype anchor)
{
    const qsizetype end = std::clamp(cursor, qsizetype(0), text.size());
    const QByteArrayView before = QByteArrayView(text).first(end);
    const QByteArrayView after = QByteArrayView(text).sliced(end);
    m_pending.surrounding = true;
    m_pending.countBefore = countCharacters(before);
    m_pending.countAfter = countCharacters(after);
    // Kept only until "done", when a sensitive box drops it.
    m_pending.before = QString::fromUtf8(before);
    m_pending.after = QString::fromUtf8(after);
    m_pending.selection = cursor != anchor;
}

void TextBox::contentType(uint32_t hints, uint32_t purpose)
{
    m_pending.content = true;
    m_pending.type = { hints, purpose };
}

TextBox::Change TextBox::done()
{
    const Pending now = m_pending;
    m_pending = Pending();
    const bool wasFocused = isFocused();
    const FieldKind kindBefore = m_content.kind();

    if (now.activated || now.deactivated) {
        m_active = now.activated;
        m_sentText = false;
        m_sentKind = false;
        m_cursor = false;
        m_cursorKnown = false;
        m_cursorSeen = false;
        m_content = ContentType();
        m_countBefore = 0;
        m_countAfter = 0;
        m_before.clear();
        m_after.clear();
        m_selection = false;
    }
    if (m_active && now.surrounding) {
        m_sentText = true;
        m_countBefore = now.countBefore;
        m_countAfter = now.countAfter;
        m_before = now.before;
        m_after = now.after;
        m_selection = now.selection;
    }
    if (m_active && now.content) {
        m_sentKind = true;
        m_content = now.type;
    }
    forgetSecrets();
    // Focus moved inside a Qt window: all that changes is what the box is like.
    const bool anotherKind = m_content.kind() != kindBefore;
    if (isFocused() && (!wasFocused || now.activated || anotherKind)) {
        return Change::Focused;
    }
    return wasFocused && !isFocused() ? Change::Unfocused : Change::None;
}

TextBox::Change TextBox::cursor(bool present)
{
    const bool wasFocused = isFocused();
    m_cursor = present;
    m_cursorKnown = true;
    m_cursorSeen = m_cursorSeen || present;
    if (isFocused() == wasFocused) {
        return Change::None;
    }
    return wasFocused ? Change::Unfocused : Change::Focused;
}

void TextBox::typed(const QString &text)
{
    m_countBefore += countCharacters(text.toUtf8());
    m_before += text;
    m_selection = false;
    forgetSecrets();
}

void TextBox::takeBefore()
{
    if (std::exchange(m_selection, false)) {
        // What's selected goes instead. The app says what's left.
        return;
    }
    if (m_countBefore > 0) {
        --m_countBefore;
    }
    m_before.chop(lastCharacterSize(m_before));
}

void TextBox::moveCursor(int step)
{
    if (std::exchange(m_selection, false)) {
        // It goes to an end of what's selected. The app says which.
        return;
    }
    if (step < 0 && m_countBefore > 0) {
        --m_countBefore;
        ++m_countAfter;
        const int size = lastCharacterSize(m_before);
        m_after.prepend(m_before.last(std::min(qsizetype(size), m_before.size())));
        m_before.chop(size);
    } else if (step > 0 && m_countAfter > 0) {
        ++m_countBefore;
        --m_countAfter;
        const int size = firstCharacterSize(m_after);
        m_before += m_after.first(std::min(qsizetype(size), m_after.size()));
        m_after.remove(0, size);
    }
}

void TextBox::forgetSecrets()
{
    if (isSensitive()) {
        m_before.clear();
        m_after.clear();
    }
}
