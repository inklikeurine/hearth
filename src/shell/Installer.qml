// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import org.kde.ki18n
import Hearth.Controls
import Hearth.Failures
import Hearth.System
import Hearth.Theme

// What the USB stick shows instead of the home screen (hearth-shell, booted with
// hearth.installer): pick a drive, say yes to erasing it, wait, turn off. Arrows
// and OK do everything; Back has nothing to go back to before the shell runs.
Window {
    id: window

    // drives, confirm, installing, done or failed.
    property string step: "drives"
    property var chosen: ({})

    function showDrives() {
        window.step = "drives";
        installer.listDrives();
    }

    color: Theme.tokens.colors.background
    height: 1080
    title: KI18n.i18n("Install Hearth")
    visibility: Window.FullScreen
    width: 1920

    Component.onCompleted: installer.listDrives()

    Binding {
        property: "screenHeight"
        target: window.Theme.tokens
        value: window.height
    }

    Installer {
        id: installer

        onFailed: reason => {
            // On screen as a code, in the log with the reason.
            console.warn("install failed:", reason);
            window.step = "failed";
            failureScreen.show();
        }
        onInstalled: {
            window.step = "done";
            turnOffButton.forceActiveFocus();
        }
        onListed: {
            if (drivesList.stops().length > 0) {
                drivesList.start();
            } else {
                noDriveRestart.forceActiveFocus();
            }
        }
    }

    Power {
        id: power
    }

    Column {
        id: page

        anchors.left: parent.left
        anchors.leftMargin: Theme.tokens.sizes.safeSide
        anchors.right: parent.right
        anchors.rightMargin: Theme.tokens.sizes.safeSide
        anchors.top: parent.top
        anchors.topMargin: Theme.tokens.sizes.safeVertical
        spacing: Theme.tokens.sizes.gap
        visible: window.step !== "failed"

        Label {
            font.pixelSize: Theme.tokens.sizes.textTitle
            text: window.step === "done" ? KI18n.i18n("Hearth is installed") : KI18n.i18n("Install Hearth on this box")
        }

        // Pick a drive.
        Column {
            spacing: Theme.tokens.sizes.gap
            visible: window.step === "drives"
            width: parent.width

            Label {
                text: installer.drives.length > 0 ? KI18n.i18n("Choose the drive Hearth goes on. Everything on it will be erased.") : KI18n.i18n("There's no drive to install on. Hearth can't go on the USB stick it started from.")
                width: parent.width
                wrapMode: Text.Wrap
            }

            FocusColumn {
                id: drivesList

                height: Math.min(implicitHeight, window.height / 2)
                width: parent.width

                Repeater {
                    model: installer.drives

                    ListRow {
                        required property var modelData

                        detail: modelData.fits ? modelData.size : KI18n.i18n("%1: too small, Hearth needs %2", modelData.size, modelData.minimum)
                        enabled: modelData.fits
                        objectName: "drive"
                        text: modelData.name

                        onClicked: {
                            window.chosen = modelData;
                            window.step = "confirm";
                            erase.forceActiveFocus();
                        }
                    }
                }
            }

            Button {
                id: noDriveRestart

                text: KI18n.i18n("Restart")
                visible: installer.drives.length === 0

                onClicked: power.restart()
            }
        }

        // Say yes to erasing it.
        Column {
            spacing: Theme.tokens.sizes.gap
            visible: window.step === "confirm"
            width: parent.width

            Label {
                text: KI18n.i18n("Everything on %1 (%2) will be erased.", window.chosen.name ?? "", window.chosen.size ?? "")
                width: parent.width
                wrapMode: Text.Wrap
            }

            Row {
                spacing: Theme.tokens.sizes.gap

                Button {
                    id: erase

                    KeyNavigation.right: back
                    primary: true
                    text: KI18n.i18n("Erase and install")

                    onClicked: {
                        window.step = "installing";
                        installer.install(window.chosen.node);
                    }
                }

                Button {
                    id: back

                    KeyNavigation.left: erase
                    text: KI18n.i18n("Back")

                    onClicked: window.showDrives()
                }
            }
        }

        // Wait.
        Column {
            spacing: Theme.tokens.sizes.gap
            visible: window.step === "installing"
            width: parent.width

            Label {
                text: KI18n.i18n("Installing. Don't remove the USB stick or turn the box off.")
                width: parent.width
                wrapMode: Text.Wrap
            }

            Rectangle {
                Accessible.name: KI18n.i18n("%1% installed", installer.progress)
                Accessible.role: Accessible.ProgressBar
                color: Theme.tokens.colors.surface
                height: Theme.tokens.sizes.gap
                radius: height / 2
                width: parent.width

                Rectangle {
                    color: Theme.tokens.colors.accent
                    height: parent.height
                    radius: parent.radius
                    width: parent.width * installer.progress / 100
                }
            }
        }

        // Turn off. Not restart: some firmware boots the stick again, and taking
        // it out while Hearth runs from it stops the page.
        Column {
            spacing: Theme.tokens.sizes.gap
            visible: window.step === "done"
            width: parent.width

            Label {
                text: KI18n.i18n("Choose Turn off. When the box is off, take the USB stick out and turn the box on.")
                width: parent.width
                wrapMode: Text.Wrap
            }

            Button {
                id: turnOffButton

                primary: true
                text: KI18n.i18n("Turn off")

                onClicked: power.turnOff()
            }
        }
    }

    FailureScreen {
        id: failureScreen

        actions: [KI18n.i18n("Try again")]
        anchors.fill: parent
        failure: Failures.describe("HEARTH-INSTALL-001")
        visible: window.step === "failed"

        onActionChosen: window.showDrives()
        onDismissed: window.showDrives()
    }
}
