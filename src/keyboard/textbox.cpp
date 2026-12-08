// SPDX-License-Identifier: GPL-3.0-or-later
#include "textbox.h"

#include <algorithm>

namespace {

// How many bytes each character takes in UTF-8, one number for each.
QList<quint8> characterSizes(QByteArrayView text)
{
    QList<quint8> sizes;
    for (const char byte : text) {
        const bool continues = (static_cast<uchar>(byte) & 0xc0U) == 0x80U;
        if (continues && !sizes.isEmpty()) {
            ++sizes.back();
        } else {
            sizes.append(1);
        }
    }
    return sizes;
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
    m_pending.sizesBefore = characterSizes(before);
    m_pending.countAfter = int(characterSizes(after).size());
    // Kept only until "done", when a password box drops it.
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
        m_sizesBefore.clear();
        m_countAfter = 0;
        m_before.clear();
        m_after.clear();
        m_selection = false;
    }
    if (m_active && now.surrounding) {
        m_sentText = true;
        m_sizesBefore = now.sizesBefore;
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
    m_sizesBefore += characterSizes(text.toUtf8());
    m_before += text;
    m_selection = false;
    forgetSecrets();
}

int TextBox::takeBefore()
{
    if (!m_before.isEmpty()) {
        // A character outside the Basic Multilingual Plane is two UTF-16 units.
        const bool pair = m_before.size() > 1 && m_before.back().isLowSurrogate()
            && m_before.at(m_before.size() - 2).isHighSurrogate();
        m_before.chop(pair ? 2 : 1);
    }
    if (m_sizesBefore.isEmpty()) {
        return 1;
    }
    const int size = m_sizesBefore.back();
    m_sizesBefore.removeLast();
    return size;
}

void TextBox::forgetSecrets()
{
    if (m_content.isSensitive()) {
        m_before.clear();
        m_after.clear();
    }
}
