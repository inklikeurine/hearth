// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.ki18n
import Hearth.Failures
import Hearth.System
import Hearth.Theme

// A failure screen on its own, for when the shell keeps crashing: hearth-session
// starts it with hearth-shell --failure CODE. OK ends it, and the session starts
// the shell again.
Window {
    id: window

    required property string code

    color: Theme.tokens.colors.background
    title: failureScreen.failure.what
    visibility: Window.FullScreen

    Component.onCompleted: failureScreen.show()

    Power {
        id: power
    }

    FailureScreen {
        id: failureScreen

        actions: [KI18n.i18n("Restart the box")]
        anchors.fill: parent
        failure: Failures.describe(window.code)
        focus: true

        // If the restart is refused, the screen stays and OK still works.
        onActionChosen: power.restart()
        onDismissed: Qt.quit()
    }
}
