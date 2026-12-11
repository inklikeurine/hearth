// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import org.kde.ki18n
import Hearth.Controls
import Hearth.System

// Box-wide: Wi-Fi networks to join or forget, and the box's name on the network.
SettingsPage {
    id: page

    required property NetworkSettings network
    // The Wi-Fi network picked from the list; empty when none is.
    property var chosen: null
    // The box's name is being typed.
    property bool naming: false
    // The network whose row has focus. The rows are made again each time
    // NetworkManager answers, so focus comes back to it.
    property string focusedSsid
    property string message

    function strength(percent: int): string {
        return percent >= 67 ? KI18n.i18n("Strong") : percent >= 34 ? KI18n.i18n("Fair") : KI18n.i18n("Weak");
    }

    function about(each: var): string {
        const parts = [page.strength(each.strength)];
        if (each.connected) {
            parts.unshift(KI18n.i18n("Connected"));
        } else if (each.saved) {
            parts.push(KI18n.i18n("Saved"));
        } else if (!each.secured) {
            parts.push(KI18n.i18n("No password"));
        }
        return parts.join(" · ");
    }

    function choose(each: var) {
        if (page.network.joining.length > 0) {
            return;
        }
        page.message = "";
        if (!each.connected && !each.saved && !each.secured) {
            page.network.join(each.ssid, "");
            return;
        }
        page.chosen = each;
        password.text = "";
        if (password.visible) {
            password.forceActiveFocus();
        } else if (join.visible) {
            join.forceActiveFocus();
        } else {
            forget.forceActiveFocus();
        }
    }

    // Back to the list, at the network that was picked.
    function closeChosen() {
        page.focusedSsid = page.chosen ? page.chosen.ssid : "";
        page.chosen = null;
        if (!page.stops().some(each => each.activeFocus)) {
            page.start();
        }
    }

    function closeNaming() {
        page.naming = false;
        nameRow.forceActiveFocus();
    }

    function goBack(): bool {
        if (page.chosen) {
            page.closeChosen();
            return true;
        }
        if (page.naming) {
            page.closeNaming();
            return true;
        }
        return page.closeChoice();
    }

    objectName: "network"

    Connections {
        function onJoined(ssid: string) {
            page.message = KI18n.i18n("Connected to %1.", ssid);
        }
        function onFailed(what: string, reason: string) {
            console.warn("network page:", what, reason);
            if (what === "join") {
                page.message = KI18n.i18n("Couldn't join. Check the password and try again.");
            } else if (what === "boxName") {
                page.message = KI18n.i18n("A name can have small letters, numbers and dashes, and can't start or end with a dash.");
            } else {
                page.message = KI18n.i18n("That didn't work. Try again.");
            }
        }

        target: page.network
    }

    Label {
        elide: Text.ElideNone
        objectName: "status"
        text: {
            const joined = page.network.networks.find(each => each.connected);
            const lines = [];
            if (page.network.wired) {
                lines.push(KI18n.i18n("Connected by cable."));
            }
            if (joined) {
                lines.push(KI18n.i18n("Connected to %1 by Wi-Fi.", joined.ssid));
            }
            if (lines.length === 0) {
                lines.push(page.network.wifi ? KI18n.i18n("Not connected. Pick a network below, or plug in a cable.") : KI18n.i18n("Not connected. Plug in a cable."));
            }
            if (page.network.joining.length > 0) {
                lines.push(KI18n.i18n("Joining %1…", page.network.joining));
            }
            return lines.join("\n");
        }
        width: parent.width
        wrapMode: Text.Wrap
    }

    Label {
        elide: Text.ElideNone
        objectName: "message"
        text: page.message
        visible: text.length > 0
        width: parent.width
        wrapMode: Text.Wrap
    }

    Label {
        elide: Text.ElideNone
        text: page.chosen ? page.chosen.ssid : ""
        visible: page.chosen !== null
        width: parent.width
    }

    TextBox {
        id: password

        echoMode: TextInput.Password
        label: KI18n.i18n("Password")
        objectName: "password"
        visible: page.chosen !== null && !page.chosen.saved
        width: parent.width

        onAccepted: join.clicked()
    }

    Button {
        id: join

        // WPA passwords are 8 characters or more.
        enabled: page.network.joining.length === 0 && (!password.visible || password.text.length >= 8)
        objectName: "join"
        primary: true
        text: KI18n.i18n("Join")
        visible: page.chosen !== null && !page.chosen.connected

        onClicked: {
            page.network.join(page.chosen.ssid, password.text);
            page.closeChosen();
        }
    }

    Button {
        id: forget

        objectName: "forget"
        text: KI18n.i18n("Forget this network")
        visible: page.chosen !== null && page.chosen.saved

        onClicked: {
            page.network.forget(page.chosen.ssid);
            page.closeChosen();
        }
    }

    Button {
        objectName: "keep"
        text: KI18n.i18n("Back to the list")
        visible: page.chosen !== null

        onClicked: page.closeChosen()
    }

    // Opens the box below to type a new name, so the keyboard doesn't come
    // up as the page opens.
    ListRow {
        id: nameRow

        detail: page.network.boxName + ".local"
        objectName: "boxName"
        text: KI18n.i18n("This box's name on the network")
        visible: page.chosen === null && !page.naming
        width: parent.width

        onClicked: {
            page.message = "";
            page.naming = true;
            name.text = page.network.boxName;
            name.forceActiveFocus();
        }
    }

    TextBox {
        id: name

        label: KI18n.i18n("This box's name on the network")
        objectName: "name"
        visible: page.naming
        width: parent.width

        onAccepted: {
            page.network.setBoxName(name.text);
            page.closeNaming();
        }
    }

    Repeater {
        id: rows

        model: page.chosen ? [] : page.network.networks

        ListRow {
            id: row

            required property var modelData

            detail: page.about(row.modelData)
            objectName: "wifi-" + row.modelData.ssid
            text: row.modelData.ssid
            width: parent?.width ?? 0

            onActiveFocusChanged: {
                if (row.activeFocus) {
                    page.focusedSsid = row.modelData.ssid;
                }
            }
            onClicked: page.choose(row.modelData)
        }

        onItemAdded: (index, item) => {
            const row = item as ListRow;
            if (row.text === page.focusedSsid && !page.stops().some(each => each.activeFocus)) {
                row.forceActiveFocus();
            }
        }
    }

    Button {
        enabled: page.network.joining.length === 0
        objectName: "lookAgain"
        text: KI18n.i18n("Look for networks again")
        visible: page.network.wifi && page.chosen === null

        onClicked: page.network.refresh()
    }
}
