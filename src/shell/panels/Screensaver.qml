// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Hearth.Theme

// A black screen with a dim clock that never stays in one place.
FocusScope {
    id: saver

    readonly property bool onScreen: saver.visible && saver.Window.visibility !== Window.Hidden

    signal dismissed

    // Where the clock is, as a share of the room it has each way: a window's size
    // can come after it's shown.
    property real across: 0.5
    property real down: 0.5

    // Somewhere else on the screen.
    function move() {
        saver.across = Math.random();
        saver.down = Math.random();
    }

    Keys.onPressed: event => {
        event.accepted = true;
        saver.dismissed();
    }
    // In the shell it's the overlay window that's shown and hidden, not this.
    onOnScreenChanged: {
        if (onScreen) {
            saver.move();
        }
    }

    Rectangle {
        Accessible.ignored: true
        anchors.fill: parent
        color: "black"
    }

    Clock {
        id: clock

        color: "#8a8a8a"
        font.pixelSize: Theme.tokens.sizes.textTitle * 2
        x: Math.round(saver.across * Math.max(0, saver.width - clock.width))
        y: Math.round(saver.down * Math.max(0, saver.height - clock.height))
    }

    Timer {
        interval: 30000
        repeat: true
        running: saver.visible

        onTriggered: saver.move()
    }

    MouseArea {
        anchors.fill: parent

        onClicked: saver.dismissed()
    }
}
