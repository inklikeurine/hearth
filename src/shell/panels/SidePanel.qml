// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Hearth.Controls
import Hearth.Theme

// A panel docked full height to the left or right edge, over whatever is
// showing, which it dims. It slides in from its edge, or fades in with reduced
// motion.
FocusScope {
    id: panel

    // How far off screen the sheet is, from 0 (in place) to 1 (out of sight).
    property real away: 0
    // What's under the panel in the same window, for Qt to blur. Without it the
    // compositor is asked to, and the panel is solid where it can't.
    property Item behind: null
    default property alias content: column.content
    // Qt.LeftEdge or Qt.RightEdge.
    property int edge: Qt.RightEdge
    property string title

    signal dismissed

    function show() {
        panel.start();
        appear.restart();
    }

    // Focuses the first control.
    function start() {
        column.current = null;
        column.start();
    }

    Accessible.name: panel.title
    Accessible.role: Accessible.Pane

    Rectangle {
        Accessible.ignored: true
        anchors.fill: parent
        color: Qt.alpha(panel.Theme.tokens.colors.background, 0.6)
    }

    // A click beside the panel closes it.
    MouseArea {
        anchors.fill: parent

        onClicked: panel.dismissed()
    }

    Item {
        id: sheet

        // Margins: TV-safe on the screen's edge, a gap on the side facing in.
        readonly property int inner: Theme.tokens.sizes.gap * 2
        readonly property bool onLeft: panel.edge === Qt.LeftEdge
        readonly property int outer: Theme.tokens.sizes.safeSide

        height: parent.height
        objectName: "sheet"
        width: Math.round(parent.height * 0.75)
        x: sheet.onLeft ? -sheet.width * panel.away : panel.width - sheet.width * (1 - panel.away)

        PanelBackground {
            anchors.fill: parent
            source: panel.behind
        }

        MouseArea {
            anchors.fill: parent
        }

        Label {
            id: heading

            anchors.left: parent.left
            anchors.leftMargin: sheet.onLeft ? sheet.outer : sheet.inner
            anchors.right: clock.left
            anchors.rightMargin: Theme.tokens.sizes.gap
            anchors.top: parent.top
            anchors.topMargin: Theme.tokens.sizes.safeVertical
            font.pixelSize: Theme.tokens.sizes.textTitle
            text: panel.title
        }

        Clock {
            id: clock

            anchors.baseline: heading.baseline
            anchors.right: parent.right
            anchors.rightMargin: sheet.onLeft ? sheet.inner : sheet.outer
            color: Theme.tokens.colors.textDim
        }

        FocusColumn {
            id: column

            anchors.bottom: parent.bottom
            anchors.bottomMargin: Theme.tokens.sizes.safeVertical
            anchors.left: parent.left
            anchors.leftMargin: (sheet.onLeft ? sheet.outer : sheet.inner) - inset
            anchors.right: parent.right
            anchors.rightMargin: (sheet.onLeft ? sheet.inner : sheet.outer) - inset
            anchors.top: heading.bottom
            anchors.topMargin: Theme.tokens.sizes.gap
            focus: true
        }
    }

    ParallelAnimation {
        id: appear

        NumberAnimation {
            duration: panel.Theme.tokens.motion.duration
            easing.bezierCurve: panel.Theme.tokens.motion.easing
            easing.type: Easing.BezierSpline
            from: panel.Theme.tokens.reducedMotion ? 0 : 1
            property: "away"
            target: panel
            to: 0
        }

        NumberAnimation {
            duration: panel.Theme.tokens.motion.duration
            from: panel.Theme.tokens.reducedMotion ? 0 : 1
            property: "opacity"
            target: sheet
            to: 1
        }
    }
}
