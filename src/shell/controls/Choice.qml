// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Hearth.Theme

// One of a few named values. Left and right step through them in place,
// stopping at the ends. Select opens the list of them, over the whole window,
// with the current one ticked; Select there picks one, Back leaves it as it was
// (the lead, 2026-12-02: Select never cycles, the arrows do).
ListRow {
    id: control

    property int current: 0
    // The list is open.
    property bool listOpen: false
    property list<string> options: []

    signal chosen(int index)

    // Closes the list without changing anything.
    function closeList() {
        if (control.listOpen) {
            control.listOpen = false;
            control.forceActiveFocus();
        }
    }

    function openList() {
        control.listOpen = true;
        const row = rows.itemAt(Math.max(0, control.current));
        if (row) {
            row.forceActiveFocus();
        }
    }

    Accessible.description: control.options[control.current] ?? ""
    Accessible.role: Accessible.ComboBox
    Keys.onLeftPressed: {
        if (control.current > 0) {
            control.chosen(control.current - 1);
        }
    }
    Keys.onRightPressed: {
        if (control.current + 1 < control.options.length) {
            control.chosen(control.current + 1);
        }
    }

    onClicked: control.openList()

    Label {
        Accessible.ignored: true
        anchors.verticalCenter: parent.verticalCenter
        color: control.Theme.tokens.colors.textDim
        horizontalAlignment: Text.AlignRight
        objectName: "value"
        text: control.options[control.current] ?? ""
        width: control.width * 0.3
    }

    Icon {
        anchors.verticalCenter: parent.verticalCenter
        name: "right"
    }

    // The list: a screen of its own, as a page is.
    FocusScope {
        id: list

        Accessible.name: control.text
        Accessible.role: Accessible.List
        height: parent?.height ?? 0
        objectName: "choiceList"
        parent: control.Window.contentItem
        visible: control.listOpen
        width: parent?.width ?? 0
        z: 100

        Keys.onEscapePressed: control.closeList()

        Rectangle {
            Accessible.ignored: true
            anchors.fill: parent
            color: control.Theme.tokens.colors.background
        }

        // Clicks don't fall through to what's behind.
        MouseArea {
            anchors.fill: parent
        }

        Label {
            id: heading

            anchors.left: parent.left
            anchors.leftMargin: control.Theme.tokens.sizes.safeSide
            anchors.top: parent.top
            anchors.topMargin: control.Theme.tokens.sizes.safeVertical
            font.pixelSize: control.Theme.tokens.sizes.textTitle
            text: control.text
            width: parent.width - 2 * control.Theme.tokens.sizes.safeSide
        }

        FocusColumn {
            anchors.bottom: parent.bottom
            anchors.bottomMargin: control.Theme.tokens.sizes.safeVertical
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: heading.bottom
            anchors.topMargin: control.Theme.tokens.sizes.gap
            focus: true
            width: Math.min(parent.width - 2 * control.Theme.tokens.sizes.safeSide, parent.height * 1.2)

            Repeater {
                id: rows

                model: control.options

                ListRow {
                    id: row

                    required property int index
                    required property string modelData

                    Accessible.checked: row.index === control.current
                    Accessible.role: Accessible.RadioButton
                    text: row.modelData
                    width: parent?.width ?? 0

                    onClicked: {
                        control.listOpen = false;
                        control.forceActiveFocus();
                        if (row.index !== control.current) {
                            control.chosen(row.index);
                        }
                    }

                    Icon {
                        anchors.verticalCenter: parent.verticalCenter
                        name: "check"
                        opacity: row.index === control.current ? 1 : 0
                    }
                }
            }
        }
    }
}
