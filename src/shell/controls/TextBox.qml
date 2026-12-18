// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T
import Hearth.Theme

// A line of text to type. The on-screen keyboard opens when it's focused.
T.TextField {
    id: control

    // What it's for, above the box.
    property string label

    Accessible.name: control.label
    Accessible.role: Accessible.EditableText
    color: Theme.tokens.colors.text
    font.family: Theme.tokens.fontFamily
    font.pixelSize: Theme.tokens.sizes.textBody
    implicitHeight: font.pixelSize * 2.2 + topPadding
    implicitWidth: 640 * Theme.tokens.screenHeight / 1080
    leftPadding: Theme.tokens.sizes.gap
    placeholderTextColor: Theme.tokens.colors.textDim
    rightPadding: leftPadding
    selectedTextColor: Theme.tokens.colors.textOnAccent
    selectionColor: Theme.tokens.colors.accent
    topPadding: control.label.length > 0 ? Theme.tokens.sizes.textSmall * 1.6 : 0
    verticalAlignment: TextInput.AlignVCenter
    z: activeFocus ? 1 : 0

    // Qt 6.12 can leave the on-screen keyboard closed when focus comes back
    // to the same box (https://github.com/inklikeurine/hearth/issues/23): it
    // sends text-input's "enable" with only what changed since the box last
    // had focus, and labwc acts on "enable" only with a commit, which Qt sends
    // only when the cursor's place or the box's hints changed. labwc also
    // passes on only what came with "enable". So while the box doesn't have
    // focus, its hints and its cursor are a little off: the "Latin" hint flips
    // (the keyboard doesn't use it) and the cursor moves to the other end.
    // When focus comes back, Qt sends all of it with "enable", then both go
    // back as they were, the hints with their binding.
    onActiveFocusChanged: {
        if (control.activeFocus) {
            Qt.callLater(away.end);
        } else {
            away.start();
        }
    }

    background: Item {
        Rectangle {
            border.color: control.Theme.tokens.colors.textDim
            border.width: 2
            color: control.Theme.tokens.colors.surface
            height: parent.height - control.topPadding
            radius: control.Theme.tokens.sizes.radius
            width: parent.width
            y: control.topPadding

            FocusRing {
                target: control
            }
        }

        Label {
            Accessible.ignored: true
            color: control.Theme.tokens.colors.textDim
            font.pixelSize: control.Theme.tokens.sizes.textSmall
            text: control.label
            width: parent.width
        }
    }

    QtObject {
        id: away

        property int cursor
        property int hints
        property bool on

        function end() {
            if (!away.on || !control.activeFocus) {
                return;
            }
            away.on = false;
            control.cursorPosition = Math.min(away.cursor, control.length);
        }

        function start() {
            if (away.on) {
                return;
            }
            away.cursor = control.cursorPosition;
            away.hints = control.inputMethodHints;
            away.on = true;
            if (control.length > 0) {
                control.cursorPosition = control.cursorPosition > 0 ? 0 : control.length;
            }
        }
    }

    Binding {
        property: "inputMethodHints"
        restoreMode: Binding.RestoreBindingOrValue
        target: control
        value: away.hints ^ Qt.ImhPreferLatin
        when: away.on
    }
}
