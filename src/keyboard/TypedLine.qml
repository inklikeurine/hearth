// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import org.kde.ki18n
import Hearth.Controls
import Hearth.Keyboard
import Hearth.Theme

// What the box holds, with its cursor, above the keys. A password box shows a dot
// for each character instead.
Rectangle {
    id: line

    readonly property real dotSize: Math.round(Theme.tokens.sizes.textBody / 2)
    // The dots before the cursor.
    readonly property int dotsBefore: Math.max(0, dotCount - keyboard.lengthAfter)
    readonly property int dotCount: keyboard.sensitive ? Math.min(keyboard.length, mostDots) : 0
    required property Keyboard keyboard
    // As many dots as fit; a longer password shows only that many.
    readonly property int mostDots: Math.max(0, Math.floor(room / (2 * dotSize)))
    readonly property real padding: Theme.tokens.sizes.gap
    // Room for the text, beside the cursor.
    readonly property real room: Math.max(0, width - 2 * padding - cursor.width)

    Accessible.name: {
        if (keyboard.sensitive) {
            return KI18n.i18np("Password, %1 character", "Password, %1 characters", keyboard.length);
        }
        const text = keyboard.textBefore + keyboard.textAfter;
        return text !== "" ? text : KI18n.i18nc("@info the line above the on-screen keyboard's keys", "Nothing typed");
    }
    Accessible.role: Accessible.StaticText
    border.color: Theme.tokens.colors.textDim
    border.width: 2
    color: Theme.tokens.colors.surface
    implicitHeight: Math.round(Theme.tokens.sizes.textBody * 1.8)
    objectName: "typedLine"
    radius: Theme.tokens.sizes.radius

    Label {
        id: before

        Accessible.ignored: true
        anchors.verticalCenter: parent.verticalCenter
        elide: Text.ElideLeft
        objectName: "typedBefore"
        text: line.keyboard.textBefore
        visible: !line.keyboard.sensitive
        // Leaves room for what's after the cursor, but never pushes the cursor
        // out of sight.
        width: Math.min(implicitWidth, Math.max(line.room - after.implicitWidth, line.room * 0.7))
        x: line.padding
    }

    Row {
        id: dots

        anchors.verticalCenter: parent.verticalCenter
        spacing: line.dotSize
        visible: line.keyboard.sensitive
        x: line.padding

        Repeater {
            model: line.dotCount
            objectName: "typedDots"

            Rectangle {
                color: line.Theme.tokens.colors.text
                height: line.dotSize
                radius: line.dotSize / 2
                width: line.dotSize
            }
        }
    }

    Rectangle {
        id: cursor

        anchors.verticalCenter: parent.verticalCenter
        color: line.Theme.tokens.colors.accent
        height: Math.round(line.Theme.tokens.sizes.textBody * 1.2)
        objectName: "typedCursor"
        width: Math.max(2, line.Theme.tokens.sizes.outline)
        x: line.keyboard.sensitive ? dots.x + Math.max(0, (2 * line.dotsBefore - 0.5) * line.dotSize) : before.x + before.width
    }

    Label {
        id: after

        Accessible.ignored: true
        anchors.verticalCenter: parent.verticalCenter
        objectName: "typedAfter"
        text: line.keyboard.textAfter
        visible: !line.keyboard.sensitive
        width: Math.max(0, line.width - line.padding - x)
        x: cursor.x + cursor.width
    }
}
