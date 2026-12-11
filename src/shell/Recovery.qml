// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import org.kde.ki18n
import Hearth.Controls
import Hearth.Failures
import Hearth.System
import Hearth.Theme

// What the box shows instead of the home screen when the image's helper opens
// the recovery menu: chosen at the boot menu, or after three starts in a row
// that never reached the home screen. Arrows and OK do everything.
Window {
    id: window

    // menu, confirm-erase, working, settings-reset, saved, no-stick, restarting
    // or failed.
    property string step: "menu"
    property string savedFolder
    property bool shownReported: false

    function showMenu() {
        window.step = "menu";
        choices.start();
    }

    color: Theme.tokens.colors.background
    height: 1080
    title: KI18n.i18n("Recovery")
    visibility: Window.FullScreen
    width: 1920

    Component.onCompleted: window.showMenu()
    // The menu showed: the next start is counted from 0 again.
    onFrameSwapped: {
        if (!window.shownReported) {
            window.shownReported = true;
            recovery.reportShown();
        }
    }

    Binding {
        property: "screenHeight"
        target: window.Theme.tokens
        value: window.height
    }

    Recovery {
        id: recovery

        onDone: (choice, detail) => {
            if (choice === "diagnostics") {
                window.savedFolder = detail;
                window.step = "saved";
                savedBack.forceActiveFocus();
            } else {
                // Previous version, safe mode and factory reset all happen at
                // the next start.
                window.step = "restarting";
                power.restart();
            }
        }
        onFailed: (choice, reason) => {
            // On screen as a code, in the log with the reason.
            console.warn("recovery:", choice, "failed:", reason);
            if (choice === "diagnostics" && reason === "no-stick") {
                window.step = "no-stick";
                noStickRetry.forceActiveFocus();
            } else {
                window.step = "failed";
                failureScreen.show();
            }
        }
    }

    Power {
        id: power

        onFailed: {
            window.step = "failed";
            failureScreen.show();
        }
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
            text: KI18n.i18n("Recovery")
        }

        // The choices.
        Column {
            spacing: Theme.tokens.sizes.gap
            visible: window.step === "menu"
            width: parent.width

            Label {
                text: recovery.afterFailedStarts ? KI18n.i18n("Hearth didn't reach the home screen three times in a row. Choose what to try.") : KI18n.i18n("Choose what to try.")
                width: parent.width
                wrapMode: Text.Wrap
            }

            FocusColumn {
                id: choices

                height: Math.min(implicitHeight, window.height * 2 / 3)
                width: parent.width

                ListRow {
                    detail: KI18n.i18n("This version is skipped from now on.")
                    objectName: "previous"
                    text: KI18n.i18n("Go back to version %1", recovery.previousVersion)
                    visible: recovery.previousVersion.length > 0

                    onClicked: {
                        window.step = "working";
                        recovery.choose("previous");
                    }
                }

                ListRow {
                    detail: KI18n.i18n("Start once with default settings and basic graphics. Nothing is deleted.")
                    objectName: "safe-mode"
                    text: KI18n.i18n("Safe mode")

                    onClicked: {
                        window.step = "working";
                        recovery.choose("safe-mode");
                    }
                }

                ListRow {
                    detail: KI18n.i18n("Hearth's settings go back to how they started. Apps and their data stay.")
                    objectName: "reset-settings"
                    text: KI18n.i18n("Reset settings")

                    onClicked: {
                        if (recovery.resetSettings()) {
                            window.step = "settings-reset";
                            settingsRestart.forceActiveFocus();
                        } else {
                            window.step = "failed";
                            failureScreen.show();
                        }
                    }
                }

                ListRow {
                    detail: KI18n.i18n("Erase profiles, apps, Wi-Fi and settings. Hearth itself stays.")
                    objectName: "factory-reset"
                    text: KI18n.i18n("Factory reset")

                    onClicked: {
                        window.step = "confirm-erase";
                        keep.forceActiveFocus();
                    }
                }

                ListRow {
                    detail: KI18n.i18n("Logs for whoever helps you. Network names, addresses and serial numbers are left out.")
                    objectName: "diagnostics"
                    text: KI18n.i18n("Save diagnostics to a USB stick")

                    onClicked: {
                        window.step = "working";
                        recovery.choose("diagnostics");
                    }
                }

                ListRow {
                    detail: KI18n.i18n("Start Hearth as usual.")
                    objectName: "restart"
                    text: KI18n.i18n("Restart")

                    onClicked: {
                        window.step = "restarting";
                        power.restart();
                    }
                }

                ListRow {
                    objectName: "turn-off"
                    text: KI18n.i18n("Turn off")

                    onClicked: {
                        window.step = "restarting";
                        power.turnOff();
                    }
                }
            }
        }

        // Say yes to erasing everything. Keep is first, so a stray OK keeps.
        Column {
            spacing: Theme.tokens.sizes.gap
            visible: window.step === "confirm-erase"
            width: parent.width

            Label {
                text: KI18n.i18n("Erase everything on this box? Profiles, apps, Wi-Fi and settings go. The box restarts and starts over, as when it was installed.")
                width: parent.width
                wrapMode: Text.Wrap
            }

            Row {
                spacing: Theme.tokens.sizes.gap

                Button {
                    id: keep

                    KeyNavigation.right: erase
                    text: KI18n.i18n("Keep everything")

                    onClicked: window.showMenu()
                }

                Button {
                    id: erase

                    KeyNavigation.left: keep
                    primary: true
                    text: KI18n.i18n("Erase everything")

                    onClicked: {
                        window.step = "working";
                        recovery.choose("factory-reset");
                    }
                }
            }
        }

        Label {
            text: KI18n.i18n("Working on it. Don't turn the box off.")
            visible: window.step === "working"
            width: parent.width
            wrapMode: Text.Wrap
        }

        Label {
            text: KI18n.i18n("Restarting.")
            visible: window.step === "restarting"
        }

        // Settings reset.
        Column {
            spacing: Theme.tokens.sizes.gap
            visible: window.step === "settings-reset"
            width: parent.width

            Label {
                text: KI18n.i18n("Hearth's settings are back to how they started. Restart to use them.")
                width: parent.width
                wrapMode: Text.Wrap
            }

            Row {
                spacing: Theme.tokens.sizes.gap

                Button {
                    id: settingsRestart

                    KeyNavigation.right: settingsBack
                    primary: true
                    text: KI18n.i18n("Restart")

                    onClicked: {
                        window.step = "restarting";
                        power.restart();
                    }
                }

                Button {
                    id: settingsBack

                    KeyNavigation.left: settingsRestart
                    text: KI18n.i18n("Back")

                    onClicked: window.showMenu()
                }
            }
        }

        // Diagnostics saved.
        Column {
            spacing: Theme.tokens.sizes.gap
            visible: window.step === "saved"
            width: parent.width

            Label {
                text: KI18n.i18n("Saved to the USB stick, in the folder %1. You can take the stick out.", window.savedFolder)
                width: parent.width
                wrapMode: Text.Wrap
            }

            Button {
                id: savedBack

                primary: true
                text: KI18n.i18n("Back")

                onClicked: window.showMenu()
            }
        }

        // No stick to save to.
        Column {
            spacing: Theme.tokens.sizes.gap
            visible: window.step === "no-stick"
            width: parent.width

            Label {
                text: KI18n.i18n("There's no USB stick Hearth can write to. Put one in and try again.")
                width: parent.width
                wrapMode: Text.Wrap
            }

            Row {
                spacing: Theme.tokens.sizes.gap

                Button {
                    id: noStickRetry

                    KeyNavigation.right: noStickBack
                    primary: true
                    text: KI18n.i18n("Try again")

                    onClicked: {
                        window.step = "working";
                        recovery.choose("diagnostics");
                    }
                }

                Button {
                    id: noStickBack

                    KeyNavigation.left: noStickRetry
                    text: KI18n.i18n("Back")

                    onClicked: window.showMenu()
                }
            }
        }
    }

    FailureScreen {
        id: failureScreen

        actions: [KI18n.i18n("Back to recovery")]
        anchors.fill: parent
        failure: Failures.describe("HEARTH-RECOVERY-001")
        visible: window.step === "failed"

        onActionChosen: window.showMenu()
        onDismissed: window.showMenu()
    }
}
