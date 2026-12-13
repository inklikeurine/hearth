// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import org.kde.ki18n
import Hearth.Controls

// What the Menu button opens: what the app in front added, then what's always
// there. A submenu or a choice's options take the menu's place; Back returns
// (docs/menu-api.md).
SidePanel {
    id: menu

    // What the app in front added: MenuContributions' items.
    property var appItems: []
    property string appName
    property bool atHome: true
    property bool canGoNext: false
    property bool canGoPrevious: false
    property bool canPlayPause: false
    property bool canSeek: false
    // A submenu or choice is open.
    readonly property bool deep: menu.page !== null
    // The app the home screen is on, which can be moved.
    property string focusedApp
    // The row last focused in the menu, to come back to when the app's next menu
    // replaces the rows.
    property string focusedRow
    // The submenu or choice open, or null. Looked up from the app's latest items,
    // so what it shows follows the app.
    readonly property var page: menu.find(menu.path)
    // The IDs of the submenu and choice open, outermost first.
    property list<string> path: []
    property bool playing: false
    property int unseen: 0

    signal appItemChosen(string id, var value)
    signal closeAppChosen
    signal homeChosen
    signal moveChosen
    signal nextChosen
    signal notificationsChosen
    signal playPauseChosen
    signal powerChosen
    signal previousChosen
    signal seekChosen(int seconds)
    signal settingsChosen

    // Leaves the submenu or choice that's open, and goes to its row.
    function back() {
        const left = menu.path[menu.path.length - 1];
        menu.path = menu.path.slice(0, -1);
        menu.focusRow("app-" + left);
    }

    function find(ids: list<string>): var {
        let found = null;
        let items = menu.atHome ? [] : menu.appItems;
        for (const id of ids) {
            found = items.find(item => item.id === id) ?? null;
            if (!found) {
                return null;
            }
            items = found.items ?? [];
        }
        return found;
    }

    // Focuses the row named NAME once it's there, or the first row.
    function focusRow(name: string) {
        Qt.callLater(() => {
            const row = menu.rowNamed(menu, name);
            if (row) {
                row.forceActiveFocus();
            } else {
                menu.start();
            }
        });
    }

    function open(id: string, focused: string) {
        menu.path = menu.path.concat([id]);
        menu.focusRow(focused);
    }

    function rowNamed(item: Item, name: string): Item {
        if (item instanceof ListRow && item.visible && item.objectName === name) {
            return item;
        }
        for (const child of Array.from(item.children)) {
            const found = menu.rowNamed(child, name);
            if (found) {
                return found;
            }
        }
        return null;
    }

    edge: Qt.LeftEdge
    title: {
        if (menu.page) {
            return menu.page.label;
        }
        return menu.atHome || menu.appName.length === 0 ? KI18n.i18n("Menu") : menu.appName;
    }

    // The app's next menu replaces the rows: focus stays where it was, and an
    // open submenu or choice that's gone closes.
    onAppItemsChanged: {
        if (menu.path.length > 0 && !menu.find(menu.path)) {
            menu.path = [];
        }
        if (menu.visible && menu.focusedRow.length > 0) {
            menu.focusRow(menu.focusedRow);
        }
    }
    onAtHomeChanged: menu.path = []
    onVisibleChanged: menu.focusedRow = ""

    Connections {
        function onActiveFocusItemChanged() {
            const focused = menu.Window.activeFocusItem;
            if (focused instanceof ListRow && menu.rowNamed(menu, focused.objectName) === focused) {
                menu.focusedRow = focused.objectName;
            }
        }

        target: menu.Window.window
    }

    // The app's items: the top page's, or the open submenu's.
    Repeater {
        model: {
            if (!menu.page) {
                return menu.atHome ? [] : menu.appItems;
            }
            return menu.page.type === "submenu" ? menu.page.items : [];
        }

        ListRow {
            id: appRow

            required property var modelData

            Accessible.checked: modelData.type === "toggle" && modelData.on
            detail: {
                if (appRow.modelData.type === "toggle") {
                    return appRow.modelData.on ? KI18n.i18n("On") : KI18n.i18n("Off");
                }
                return appRow.modelData.type === "choice" ? appRow.modelData.options[appRow.modelData.current] : "";
            }
            enabled: appRow.modelData.enabled
            iconName: appRow.modelData.type === "submenu" ? "right" : ""
            objectName: "app-" + appRow.modelData.id
            text: appRow.modelData.label
            width: parent?.width ?? 0

            // What it shows only changes when the app says so.
            onClicked: {
                const item = appRow.modelData;
                if (item.type === "toggle") {
                    menu.appItemChosen(item.id, !item.on);
                } else if (item.type === "choice") {
                    menu.open(item.id, "option-" + item.current);
                } else if (item.type === "submenu") {
                    menu.open(item.id, "");
                } else {
                    menu.appItemChosen(item.id, true);
                    menu.dismissed();
                }
            }
        }
    }

    // A choice's options, the current one ticked.
    Repeater {
        model: menu.page?.type === "choice" ? menu.page.options : []

        ListRow {
            id: optionRow

            required property int index
            required property string modelData

            Accessible.checked: optionRow.index === menu.page?.current
            iconName: optionRow.index === menu.page?.current ? "check" : "none"
            objectName: "option-" + optionRow.index
            text: optionRow.modelData
            width: parent?.width ?? 0

            onClicked: {
                menu.appItemChosen(menu.page.id, optionRow.index);
                menu.back();
            }
        }
    }

    ListRow {
        iconName: menu.playing ? "pause" : "play"
        objectName: "playPause"
        text: menu.playing ? KI18n.i18n("Pause") : KI18n.i18n("Play")
        visible: menu.canPlayPause && !menu.deep
        width: parent.width

        onClicked: menu.playPauseChosen()
    }

    ListRow {
        iconName: "left"
        objectName: "seekBack"
        text: KI18n.i18n("Back 10 seconds")
        visible: menu.canPlayPause && menu.canSeek && !menu.deep
        width: parent.width

        onClicked: menu.seekChosen(-10)
    }

    ListRow {
        iconName: "right"
        objectName: "seekForward"
        text: KI18n.i18n("Forward 10 seconds")
        visible: menu.canPlayPause && menu.canSeek && !menu.deep
        width: parent.width

        onClicked: menu.seekChosen(10)
    }

    ListRow {
        iconName: "none"
        objectName: "next"
        text: KI18n.i18n("Next")
        visible: menu.canPlayPause && menu.canGoNext && !menu.deep
        width: parent.width

        onClicked: menu.nextChosen()
    }

    ListRow {
        iconName: "none"
        objectName: "previous"
        text: KI18n.i18n("Previous")
        visible: menu.canPlayPause && menu.canGoPrevious && !menu.deep
        width: parent.width

        onClicked: menu.previousChosen()
    }

    ListRow {
        iconName: "home"
        objectName: "home"
        text: KI18n.i18n("Go home")
        visible: !menu.atHome && !menu.deep
        width: parent.width

        onClicked: menu.homeChosen()
    }

    ListRow {
        iconName: "close"
        objectName: "close"
        text: KI18n.i18n("Close %1", menu.appName)
        visible: menu.appName.length > 0 && !menu.deep
        width: parent.width

        onClicked: menu.closeAppChosen()
    }

    ListRow {
        iconName: "move"
        objectName: "move"
        text: KI18n.i18n("Move %1", menu.focusedApp)
        visible: menu.atHome && menu.focusedApp.length > 0 && !menu.deep
        width: parent.width

        onClicked: menu.moveChosen()
    }

    ListRow {
        iconName: "bell"
        objectName: "notifications"
        text: menu.unseen > 0 ? KI18n.i18np("Notifications (1 new)", "Notifications (%1 new)", menu.unseen) : KI18n.i18n("Notifications")
        visible: !menu.deep
        width: parent.width

        onClicked: menu.notificationsChosen()
    }

    ListRow {
        iconName: "settings"
        objectName: "settings"
        text: KI18n.i18n("Settings")
        visible: !menu.deep
        width: parent.width

        onClicked: menu.settingsChosen()
    }

    ListRow {
        iconName: "power"
        objectName: "power"
        text: KI18n.i18n("Power")
        visible: !menu.deep
        width: parent.width

        onClicked: menu.powerChosen()
    }
}
