// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import org.kde.ki18n
import Hearth.Apps
import Hearth.Controls
import Hearth.Failures
import Hearth.Overlays
import Hearth.Panels
import Hearth.Session
import Hearth.Settings
import Hearth.System
import Hearth.Theme

// The shell's window, and what ties it to the session around it.
Window {
    id: window

    // What the failure screen is showing, and the app "Try again" opens.
    property failureText failure
    property string failedApp
    property bool homeReported: false
    // Inside a Hearth session, rather than in a window on a desktop.
    property bool inSession: false
    // The menu is drawn in this window over Hearth's own screens, so Qt can blur
    // them, and in an overlay over apps.
    property bool menuHere: false
    property bool menuShown: false
    // The menu on screen, in the shell's window or as an overlay.
    property SystemMenu shownMenu: null
    property bool settingsOpen: false

    // Every screen over what's in front goes, so the next one is alone.
    function dismiss() {
        failureOverlay.shown = false;
        window.menuShown = false;
        notificationOverlay.shown = false;
        powerOverlay.shown = false;
        question.shown = false;
    }

    function fail(code: string, appId: string, name: string) {
        // On screen, in the log, and nowhere else.
        console.warn(code, name);
        window.dismiss();
        window.failedApp = appId;
        window.failure = Failures.describe(code, name);
        failureOverlay.shown = true;
    }

    function handle(command: string) {
        idleWatcher.activity();
        saverWatch.activity();
        if (saverOverlay.shown) {
            // The press that ends the screensaver does nothing else.
            saverOverlay.shown = false;
            return;
        }
        if (!presses.allows(command)) {
            return;
        }
        switch (command) {
        case "volume-up":
            volume.up();
            break;
        case "volume-down":
            volume.down();
            break;
        case "volume-mute":
            volume.toggleMute();
            break;
        // For the session test, in dev sessions only.
        case "test-screensaver-quick":
            appIdle.setQuick(true);
            break;
        case "test-screensaver-normal":
            appIdle.setQuick(false);
            break;
        default:
            router.handle(command);
        }
    }

    function openSettings() {
        window.dismiss();
        switcher.goHome();
        window.settingsOpen = true;
        settingsScreen.show();
    }

    function showHome() {
        window.settingsOpen = false;
        homeScreen.moving = false;
        homeScreen.forceActiveFocus();
    }

    color: Theme.tokens.colors.background
    height: 1080
    title: KI18n.i18n("Hearth")
    visibility: window.inSession ? Window.FullScreen : Window.Windowed
    width: 1920

    Component.onCompleted: {
        if (window.inSession) {
            server.listen();
        }
        if (boxRecovery.safeMode) {
            notificationService.post(KI18n.i18n("Safe mode"), KI18n.i18n("Default settings and basic graphics, for this start only. Restart to go back to usual."));
        }
        if (updates.rolledBack.length > 0) {
            window.fail("HEARTH-UPDATE-001", "", updates.rolledBack);
            updates.markRollbackSeen();
        }
    }
    // The first picture on screen: the boot counts as good.
    onFrameSwapped: {
        if (window.inSession && !window.homeReported) {
            window.homeReported = true;
            updates.reportHome();
        }
    }

    Binding {
        property: "screenHeight"
        target: window.Theme.tokens
        value: window.height
    }

    Binding {
        property: "textScale"
        target: window.Theme.tokens
        value: shellSettings.textPercent / 100
    }

    Binding {
        property: "reducedMotion"
        target: window.Theme.tokens
        value: shellSettings.reducedMotion
    }

    Binding {
        property: "reduceTransparency"
        target: window.Theme.tokens
        value: shellSettings.reduceTransparency
    }

    ShellSettings {
        id: shellSettings

        objectName: "shellSettings"
        readonly property var keys: [shellSettings.extraKeys, shellSettings.repeatSpeed]
        property string usedTheme

        function useTheme() {
            if (shellSettings.theme !== shellSettings.usedTheme) {
                shellSettings.usedTheme = shellSettings.theme;
                if (!window.Theme.tokens.loadBuiltin(shellSettings.theme)) {
                    // A theme this version doesn't have.
                    window.Theme.tokens.loadBuiltin("dark");
                }
            }
        }

        Component.onCompleted: shellSettings.useTheme()
        onChanged: shellSettings.useTheme()
        onKeysChanged: labwc.apply()
    }

    LabwcConfig {
        id: labwc

        settings: shellSettings
    }

    PressFilter {
        id: presses

        active: shellSettings.ignoreDoublePresses
    }

    AppList {
        id: appList

        settings: shellSettings
    }

    AppLauncher {
        id: appLauncher
    }

    WaylandWindows {
        id: sessionWindows
    }

    AppSwitcher {
        id: switcher

        apps: appList
        launcher: appLauncher
        windows: sessionWindows

        onCouldNotStart: (id, name) => window.fail("HEARTH-APP-001", id, name)
        onCrashed: (id, name) => window.fail("HEARTH-APP-003", id, name)
        onEndedEarly: (id, name) => window.fail("HEARTH-APP-002", id, name)
        onStillOpen: {
            window.dismiss();
            question.shown = true;
        }
    }

    MenuContributions {
        id: contributions

        launcher: appLauncher
    }

    MediaPlayers {
        id: players
    }

    NetworkState {
        id: networkState
    }

    Power {
        id: boxPower

        onFailed: window.fail("HEARTH-POWER-001", "", "")
    }

    Volume {
        id: volume

        onFailed: volumeBar.show(true)
        onShown: volumeBar.show(false)
    }

    Notifications {
        id: notificationService

        onArrived: (app, summary, body) => popup.show(app, summary, body)
    }

    // A new version waits for a restart. Quiet means nobody has pressed anything
    // for ten minutes, no app holds the screen on, and no sound is playing.
    AppIdleWatcher {
        id: quietWatch

        running: window.inSession
        seconds: 600
    }

    // Only to say when this start runs in safe mode.
    Recovery {
        id: boxRecovery
    }

    Updates {
        id: updates

        inputIdle: quietWatch.idle

        onRestartNow: boxPower.restart()
        onWaitingLong: notificationService.post(KI18n.i18n("An update is ready"), KI18n.i18n("The box restarts to finish it when nobody's watching. To finish it now, restart it from the power menu."))
    }

    // Apps asking over the session bus for the screen to stay on.
    ScreenSaverInhibits {
        id: keepOn

        active: saverOverlay.shown
    }

    // For dimming what's always on screen.
    IdleWatcher {
        id: idleWatcher

        seconds: 60
    }

    // The home screen and settings, where pointer movement doesn't count.
    IdleWatcher {
        id: saverWatch

        running: switcher.homeInFront && !failureOverlay.shown
        seconds: shellSettings.screensaverMinutes * 60

        onIdleChanged: saverOverlay.shown = idle
    }

    // Over apps, as labwc sees it. An app playing a film holds it off, if it
    // asks for the screen to stay on, through Wayland or the session bus.
    AppIdleWatcher {
        id: appIdle

        running: !switcher.homeInFront && !failureOverlay.shown && !keepOn.inhibited
        seconds: shellSettings.screensaverMinutes * 60

        onIdleChanged: saverOverlay.shown = idle
    }

    CommandServer {
        id: server

        state: ({
                failure: failureOverlay.shown ? window.failure.code : "",
                home: switcher.homeInFront,
                keyboard: server.keyboardShown,
                menu: window.menuShown,
                moving: homeScreen.moving,
                notifications: notificationOverlay.shown,
                opening: switcher.openingName,
                power: powerOverlay.shown,
                question: question.shown,
                running: switcher.runningId,
                screensaver: saverOverlay.shown,
                settings: window.settingsOpen,
                textBox: server.textBoxFocused,
                theme: shellSettings.usedTheme,
                unseen: notificationService.unseen,
                volume: volumeBar.showing
            })

        onCommand: name => window.handle(name)
    }

    KeyRouter {
        id: router

        homeInFront: switcher.homeInFront
        keyboardShown: server.keyboardShown
        menuDeep: window.shownMenu?.deep ?? false
        menuOpen: window.menuShown
        screenOpen: failureOverlay.shown || question.shown || notificationOverlay.shown || powerOverlay.shown
        textBoxFocused: server.textBoxFocused

        onCloseKeyboard: server.hideKeyboard()
        onCloseMenu: window.menuShown = false
        onMenuBack: window.shownMenu?.back()
        onDeleteBackward: server.sendBackspace()
        onGoHome: {
            window.dismiss();
            switcher.goHome();
            window.showHome();
        }
        onHomeBack: {
            if (window.settingsOpen) {
                settingsScreen.goBack();
            } else {
                homeScreen.goBack();
            }
        }
        onOpenMenu: {
            window.dismiss();
            homeScreen.moving = false;
            players.look();
            window.menuHere = switcher.homeInFront;
            window.menuShown = true;
        }
        onScreenBack: {
            // Back on the question about an app that won't close: leave it be.
            if (question.shown) {
                switcher.returnToApp();
            }
            window.dismiss();
        }
    }

    // Hearth's own screens: what the menu blurs when it's drawn over them.
    Item {
        id: screens

        anchors.fill: parent

        HomeScreen {
            id: homeScreen

            anchors.fill: parent
            apps: appList
            enabled: !window.settingsOpen
            focus: !window.settingsOpen
            network: networkState.kind
            openingName: switcher.openingName
            resting: idleWatcher.idle
            settings: shellSettings
            unseen: notificationService.unseen
            visible: !window.settingsOpen

            onAppChosen: index => switcher.open(index)
            onBellPressed: notificationOverlay.shown = true
            onPowerPressed: powerOverlay.shown = true
        }

        SettingsScreen {
            id: settingsScreen

            anchors.fill: parent
            enabled: window.settingsOpen
            focus: window.settingsOpen
            power: boxPower
            recovery: boxRecovery
            settings: shellSettings
            visible: window.settingsOpen

            onClosed: window.showHome()
        }
    }

    Component {
        id: menuComponent

        SystemMenu {
            appItems: contributions.appId === switcher.runningId ? contributions.items : []
            appName: switcher.runningName
            atHome: switcher.homeInFront
            canGoNext: players.canGoNext
            canGoPrevious: players.canGoPrevious
            canPlayPause: players.available
            canSeek: players.canSeek
            edge: shellSettings.menuOnRight ? Qt.RightEdge : Qt.LeftEdge
            focus: true
            focusedApp: window.settingsOpen ? "" : homeScreen.focusedApp
            playing: players.playing
            unseen: notificationService.unseen

            // Actions close the menu themselves; toggles and choices keep it open.
            onAppItemChosen: (id, value) => contributions.choose(id, value)
            onCloseAppChosen: {
                window.dismiss();
                switcher.closeApp();
            }
            onDismissed: window.dismiss()
            onHomeChosen: router.handle("home")
            onMoveChosen: {
                window.dismiss();
                homeScreen.startMoving();
            }
            onNextChosen: {
                players.next();
                window.dismiss();
            }
            onNotificationsChosen: {
                window.dismiss();
                notificationOverlay.shown = true;
            }
            onPlayPauseChosen: {
                players.playPause();
                window.dismiss();
            }
            onPowerChosen: {
                window.dismiss();
                powerOverlay.shown = true;
            }
            onPreviousChosen: {
                players.previous();
                window.dismiss();
            }
            onSeekChosen: seconds => {
                players.seek(seconds);
                window.dismiss();
            }
            onSettingsChosen: window.openSettings()
        }
    }

    Loader {
        id: menuInWindow

        active: window.menuShown && window.menuHere
        anchors.fill: parent
        focus: menuInWindow.active
        sourceComponent: menuComponent

        onActiveChanged: {
            if (!menuInWindow.active) {
                (window.settingsOpen ? settingsScreen : homeScreen).forceActiveFocus();
            }
        }
        onLoaded: {
            window.shownMenu = item as SystemMenu;
            (item as SystemMenu).behind = screens;
            (item as SystemMenu).show();
            (item as SystemMenu).forceActiveFocus();
        }
    }

    Overlay {
        id: menuOverlay

        name: "menu"
        shown: window.menuShown && !window.menuHere

        Loader {
            active: menuOverlay.visible
            anchors.fill: parent
            focus: true
            sourceComponent: menuComponent

            onLoaded: {
                window.shownMenu = item as SystemMenu;
                (item as SystemMenu).show();
            }
        }
    }

    Overlay {
        id: notificationOverlay

        name: "notifications"

        onVisibleChanged: {
            notificationService.markSeen();
            if (visible) {
                notificationList.show();
            }
        }

        NotificationList {
            id: notificationList

            anchors.fill: parent
            // The lead's call (2026-12-01): opposite the menu.
            edge: shellSettings.menuOnRight ? Qt.LeftEdge : Qt.RightEdge
            focus: true
            notifications: notificationService
            objectName: "notificationList"

            onDismissed: window.dismiss()
        }
    }

    Overlay {
        id: powerOverlay

        name: "power"

        onVisibleChanged: {
            if (visible) {
                powerDialog.show();
            }
        }

        Dialog {
            id: powerDialog

            answers: [KI18n.i18n("Sleep"), KI18n.i18n("Restart"), KI18n.i18n("Turn off"), KI18n.i18n("Cancel")]
            focus: true
            title: KI18n.i18n("Power")

            onAnswered: index => {
                window.dismiss();
                [() => boxPower.sleep(), () => boxPower.restart(), () => boxPower.turnOff(), () => {}][index]();
            }
        }
    }

    Overlay {
        id: failureOverlay

        name: "failure"

        onVisibleChanged: {
            if (visible) {
                failureScreen.show();
            }
        }

        FailureScreen {
            id: failureScreen

            actions: window.failedApp.length > 0 ? [KI18n.i18n("Try again")] : []
            anchors.fill: parent
            failure: window.failure
            focus: true

            onActionChosen: {
                window.dismiss();
                switcher.openById(window.failedApp);
            }
            onDismissed: window.dismiss()
        }
    }

    Overlay {
        id: question

        name: "question"

        onVisibleChanged: {
            if (visible) {
                stillOpenDialog.show();
            }
        }

        Dialog {
            id: stillOpenDialog

            answers: [KI18n.i18n("Go back to it"), KI18n.i18n("Close it anyway")]
            focus: true
            text: KI18n.i18n("It may be asking whether to save something. Closing it anyway loses what isn't saved.")
            title: KI18n.i18n("%1 is still open", switcher.runningName)

            onAnswered: index => {
                window.dismiss();
                if (index === 0) {
                    switcher.returnToApp();
                } else {
                    switcher.forceClose();
                }
            }
        }
    }

    // What only shows for a moment, and takes no keys.
    Overlay {
        name: "brief"
        shown: volumeBar.showing || popup.showing
        takesKeyboard: false

        VolumeBar {
            id: volumeBar

            anchors.bottom: parent.bottom
            anchors.bottomMargin: Theme.tokens.sizes.safeVertical
            anchors.horizontalCenter: parent.horizontalCenter
            muted: volume.muted
            percent: volume.percent
        }

        NotificationPopup {
            id: popup

            objectName: "notificationPopup"

            anchors.right: parent.right
            anchors.rightMargin: Theme.tokens.sizes.safeSide
            anchors.top: parent.top
            // Below the status row, so the bell's count stays in sight.
            anchors.topMargin: homeScreen.statusBottom + Theme.tokens.sizes.gap
        }
    }

    Overlay {
        id: saverOverlay

        name: "screensaver"

        Screensaver {
            anchors.fill: parent
            focus: true

            onDismissed: saverOverlay.shown = false
        }
    }
}
