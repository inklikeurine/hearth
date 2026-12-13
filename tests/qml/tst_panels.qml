// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Hearth.Controls
import Hearth.Panels
import Hearth.System
import Hearth.Theme

Item {
    id: root

    height: 1080
    width: 1920

    Notifications {
        id: service
    }

    SystemMenu {
        id: menu

        anchors.fill: parent
        visible: false
    }

    NotificationList {
        id: list

        anchors.fill: parent
        notifications: service
        visible: false
    }

    StatusBar {
        id: bar

        x: 1000
        y: 100
    }

    VolumeBar {
        id: volumeBar
    }

    Screensaver {
        id: saver

        anchors.fill: parent
        visible: false
    }

    BurnInGuard {
        id: guard

        Rectangle {
            id: guarded

            height: 50
            width: 50
        }
    }

    SignalSpy {
        id: spy
    }

    SignalSpy {
        id: closed

        signalName: "dismissed"
        target: menu
    }

    Component {
        id: saverWindow

        Window {
            readonly property Screensaver saver: inner

            height: 600
            width: 800

            Screensaver {
                id: inner

                anchors.fill: parent
            }
        }
    }

    TestCase {
        function texts(panel: Item): list<string> {
            const found = [];
            const visit = item => {
                if (item instanceof ListRow && item.visible) {
                    found.push(item.text);
                }
                Array.from(item.children).forEach(visit);
            };
            visit(panel);
            return found;
        }

        function focusedText(): string {
            const row = root.Window.activeFocusItem as ListRow;
            return row ? row.text : "nothing";
        }

        function watch(target: Item, signalName: string) {
            spy.target = null;
            spy.signalName = signalName;
            spy.target = target;
            spy.clear();
        }

        function cleanup() {
            menu.Theme.tokens.reducedMotion = false;
            menu.edge = Qt.LeftEdge;
            menu.visible = false;
            list.visible = false;
            saver.visible = false;
            menu.appItems = [];
            menu.canSeek = false;
            menu.canGoNext = false;
            menu.canGoPrevious = false;
            closed.clear();
        }

        function openApp(items: var) {
            menu.atHome = false;
            menu.appName = "Films";
            menu.canPlayPause = false;
            menu.appItems = items;
            menu.visible = true;
            menu.show();
        }

        function captions(size: int): var {
            return [
                {
                    id: "audio",
                    type: "choice",
                    label: "Audio",
                    options: ["English", "French"],
                    current: 1,
                    enabled: true
                },
                {
                    id: "style",
                    type: "submenu",
                    label: "Caption style",
                    enabled: true,
                    items: [
                        {
                            id: "big",
                            type: "toggle",
                            label: "Bigger",
                            on: false,
                            enabled: true
                        },
                        {
                            id: "size",
                            type: "choice",
                            label: "Size",
                            options: ["Small", "Medium", "Large"],
                            current: size,
                            enabled: true
                        }
                    ]
                }
            ];
        }

        function test_menuAtHome() {
            menu.atHome = true;
            menu.appName = "";
            menu.focusedApp = "Films";
            menu.canPlayPause = false;
            menu.visible = true;
            menu.show();
            compare(texts(menu), ["Move Films", "Notifications", "Settings", "Power"]);
            compare(focusedText(), "Move Films");
        }

        function test_menuInAnApp() {
            menu.atHome = false;
            menu.appName = "Films";
            menu.canPlayPause = true;
            menu.playing = true;
            menu.unseen = 2;
            menu.visible = true;
            menu.show();
            compare(texts(menu), ["Pause", "Go home", "Close Films", "Notifications (2 new)", "Settings", "Power"]);
            menu.unseen = 0;
            watch(menu, "closeAppChosen");
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Return);
            compare(spy.count, 1);
        }

        function test_menuShowsWhatTheAppAdded() {
            openApp([
                {
                    id: "next",
                    type: "action",
                    label: "Next <b>episode</b>",
                    enabled: true
                },
                {
                    id: "off",
                    type: "action",
                    label: "Not now",
                    enabled: false
                },
                {
                    id: "subtitles",
                    type: "toggle",
                    label: "Subtitles",
                    on: true,
                    enabled: true
                }
            ]);
            // Markup stays text.
            compare(focusedText(), "Next <b>episode</b>");
            watch(menu, "appItemChosen");
            keyClick(Qt.Key_Return);
            compare(spy.signalArguments[0][0], "next");
            compare(closed.count, 1, "an action closes the menu");
            // One that can't be chosen is passed over.
            keyClick(Qt.Key_Down);
            compare(focusedText(), "Subtitles");
            keyClick(Qt.Key_Return);
            compare(spy.signalArguments[1][0], "subtitles");
            compare(spy.signalArguments[1][1], false);
            compare(closed.count, 1, "a toggle keeps it open");
            menu.atHome = true;
            verify(!texts(menu).includes("Subtitles"));
        }

        function test_theAppsNextMenuKeepsTheFocus() {
            const items = captions(0);
            openApp(items);
            keyClick(Qt.Key_Down);
            compare(focusedText(), "Caption style");
            menu.appItems = captions(2);
            tryVerify(() => focusedText() === "Caption style");
        }

        function test_aChoiceTakesTheMenusPlace() {
            openApp(captions(0));
            watch(menu, "appItemChosen");
            keyClick(Qt.Key_Return);
            compare(menu.title, "Audio");
            compare(texts(menu), ["English", "French"]);
            tryVerify(() => focusedText() === "French", 1000, "the current one is focused");
            verify(menu.deep);
            keyClick(Qt.Key_Up);
            keyClick(Qt.Key_Return);
            compare(spy.signalArguments[0][0], "audio");
            compare(spy.signalArguments[0][1], 0);
            compare(closed.count, 0, "a choice keeps the menu open");
            verify(!menu.deep);
            compare(menu.title, "Films");
            tryVerify(() => focusedText() === "Audio", 1000, "back on its row");
        }

        function test_backLeavesAChoiceAsItWas() {
            openApp(captions(0));
            watch(menu, "appItemChosen");
            keyClick(Qt.Key_Return);
            keyClick(Qt.Key_Up);
            menu.back();
            compare(spy.count, 0);
            verify(!menu.deep);
            tryVerify(() => focusedText() === "Audio");
        }

        function test_aSubmenuTakesTheMenusPlace() {
            openApp(captions(1));
            watch(menu, "appItemChosen");
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Return);
            compare(menu.title, "Caption style");
            compare(texts(menu), ["Bigger", "Size"]);
            tryVerify(() => focusedText() === "Bigger");
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Return);
            compare(menu.title, "Size");
            compare(texts(menu), ["Small", "Medium", "Large"]);
            tryVerify(() => focusedText() === "Medium");
            menu.back();
            compare(menu.title, "Caption style");
            tryVerify(() => focusedText() === "Size");
            menu.back();
            compare(menu.title, "Films");
            tryVerify(() => focusedText() === "Caption style");
            compare(spy.count, 0);
        }

        function test_anOpenChoiceFollowsTheApp() {
            openApp(captions(0));
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Return);
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Return);
            menu.appItems = captions(2);
            verify(menu.rowNamed(menu, "option-2").Accessible.checked, "the tick moves");
            verify(!menu.rowNamed(menu, "option-0").Accessible.checked);
            menu.appItems = [];
            verify(!menu.deep, "gone with the app's item");
            compare(menu.title, "Films");
        }

        function test_mediaControlsAreWhatThePlayerCanDo() {
            openApp([]);
            menu.canPlayPause = true;
            menu.playing = true;
            menu.canSeek = true;
            menu.canGoNext = true;
            menu.start();
            compare(texts(menu).slice(0, 4), ["Pause", "Back 10 seconds", "Forward 10 seconds", "Next"]);
            verify(!texts(menu).includes("Previous"));
            watch(menu, "seekChosen");
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Return);
            compare(spy.signalArguments[0][0], -10);
            menu.canPlayPause = false;
            verify(!texts(menu).includes("Back 10 seconds"), "no player, no controls");
        }

        function test_clickBesideThePanelClosesIt() {
            menu.visible = true;
            menu.show();
            tryCompare(findChild(menu, "sheet"), "x", 0);
            watch(menu, "dismissed");
            mouseClick(root, 1800, 900);
            compare(spy.count, 1);
            mouseClick(root, 100, 1060);
            compare(spy.count, 1);
        }

        function test_menuSlidesInFromTheLeft() {
            const sheet = findChild(menu, "sheet");
            menu.visible = true;
            menu.show();
            verify(sheet.x < 0, "it starts off screen");
            tryCompare(sheet, "x", 0);
        }

        function test_menuCanDockOnTheRight() {
            const sheet = findChild(menu, "sheet");
            menu.edge = Qt.RightEdge;
            menu.visible = true;
            menu.show();
            verify(sheet.x > root.width - sheet.width, "it starts off screen");
            tryCompare(sheet, "x", root.width - sheet.width);
            watch(menu, "dismissed");
            mouseClick(root, 100, 900);
            compare(spy.count, 1);
        }

        function test_menuFadesInsteadWithLessMovement() {
            const sheet = findChild(menu, "sheet");
            menu.Theme.tokens.reducedMotion = true;
            menu.visible = true;
            menu.show();
            compare(sheet.x, 0);
            verify(sheet.opacity < 1, "it fades in");
            tryCompare(sheet, "opacity", 1);
        }

        function test_notifications() {
            list.visible = true;
            list.show();
            compare(texts(list), ["Close"]);
            verify(findChild(list, "nothing").visible);
        }

        function test_statusBarNetwork_data() {
            return [
                {
                    tag: "wired",
                    kind: NetworkState.Wired,
                    icon: "wired"
                },
                {
                    tag: "wifi",
                    kind: NetworkState.Wifi,
                    icon: "wifi"
                },
                {
                    tag: "none",
                    kind: NetworkState.None,
                    icon: "none"
                }
            ];
        }

        function test_statusBarNetwork(data: var) {
            bar.network = data.kind;
            const icon = findChild(bar, "network");
            verify(icon.visible);
            compare(icon.name, data.icon);
            verify(icon.Accessible.name.length > 0);
            bar.network = NetworkState.Unknown;
            verify(!icon.visible);
        }

        function test_statusBarNoInternet() {
            const noInternet = findChild(bar, "noInternet");
            const icon = findChild(bar, "network");
            bar.network = NetworkState.Wifi;
            verify(!noInternet.visible);
            const online = icon.Accessible.name;
            bar.internet = false;
            verify(noInternet.visible);
            verify(icon.Accessible.name !== online);
            bar.network = NetworkState.None;
            verify(!noInternet.visible);
            bar.internet = true;
            bar.network = NetworkState.Unknown;
        }

        function test_statusBarButtons() {
            bar.forceActiveFocus();
            verify(findChild(bar, "bell").activeFocus);
            watch(bar, "bellPressed");
            keyClick(Qt.Key_Return);
            compare(spy.count, 1);
            keyClick(Qt.Key_Right);
            watch(bar, "powerPressed");
            keyClick(Qt.Key_Return);
            compare(spy.count, 1);
        }

        function test_statusBarEndsWithTheClockAndDate() {
            const clock = findChild(bar, "clock");
            const date = findChild(bar, "date");
            const now = new Date();
            verify(date.text.includes(String(now.getDate())), date.text);
            verify(!date.text.includes(String(now.getFullYear())), "no year: " + date.text);
            for (const name of ["bell", "power", "profile"]) {
                verify(findChild(bar, name).x < clock.x, name + " is left of the clock");
            }
            verify(clock.x < date.x);
            compare(date.x + date.width, bar.width);
        }

        function test_statusBarShowsTheProfileAsAPicture() {
            const profile = findChild(bar, "profile");
            const picture = findChild(bar, "picture");
            verify(!profile.visible);
            bar.profileName = "Sam";
            verify(profile.visible);
            compare(profile.Accessible.name, "Profile: Sam");
            // Nothing on screen spells the name.
            const visit = item => {
                if (item instanceof Label && item.visible) {
                    verify(!item.text.includes("Sam"), item.text);
                }
                Array.from(item.children).forEach(visit);
            };
            visit(bar);
            verify(!picture.visible);
            bar.profilePicture = "data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'><circle cx='4' cy='4' r='4' fill='red'/></svg>";
            tryCompare(picture, "visible", true);
            bar.profilePicture = "";
            bar.profileName = "";
        }

        function test_volume() {
            volumeBar.percent = 45;
            volumeBar.muted = false;
            volumeBar.show(false);
            verify(volumeBar.visible);
            compare(findChild(volumeBar, "value").text, "45%");
            volumeBar.muted = true;
            compare(findChild(volumeBar, "value").text, "Muted");
            volumeBar.show(true);
            compare(findChild(volumeBar, "value").text, "No sound output found");
            tryVerify(() => !volumeBar.visible, 3000);
        }

        function test_screensaverEndsOnAnyKey() {
            saver.visible = true;
            saver.forceActiveFocus();
            watch(saver, "dismissed");
            keyClick(Qt.Key_F7);
            compare(spy.count, 1);
            mouseClick(saver, 10, 10);
            compare(spy.count, 2);
        }

        function test_screensaverClockMoves() {
            const clock = Array.from(saver.children).find(child => child instanceof Clock);
            const places = new Set();
            for (let i = 0; i < 10; ++i) {
                saver.move();
                verify(clock.x >= 0 && clock.x + clock.width <= saver.width);
                verify(clock.y >= 0 && clock.y + clock.height <= saver.height);
                places.add(clock.x + "," + clock.y);
            }
            verify(places.size > 5);
        }

        // As in the shell, where the overlay window is shown, not the screensaver.
        function test_screensaverMovesTheClockWhenItsWindowShows() {
            const window = createTemporaryObject(saverWindow, root);
            const clock = Array.from(window.saver.children).find(child => child instanceof Clock);
            window.saver.across = 0;
            window.saver.down = 0;
            window.visible = true;
            tryVerify(() => clock.x !== 0 || clock.y !== 0);
            verify(clock.x + clock.width <= window.saver.width);
            verify(clock.y + clock.height <= window.saver.height);
        }

        function test_burnInGuardMovesAFewPixels() {
            const places = new Set();
            for (let i = 0; i < 8; ++i) {
                guard.step = i;
                const place = guarded.mapToItem(guard, 0, 0);
                verify(Math.abs(place.x) <= guard.reach && Math.abs(place.y) <= guard.reach);
                places.add(place.x + "," + place.y);
            }
            verify(places.size >= 6);
        }

        name: "Panels"
        when: windowShown
    }
}
