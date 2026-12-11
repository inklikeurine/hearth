// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.ki18n
import Hearth.Controls
import Hearth.System

// This profile's settings back to how they started, or the whole box erased.
// Each asks first, with keeping things focused.
SettingsPage {
    id: page

    required property BoxSettings box
    required property Power power
    required property Recovery recovery
    // "", "settings" or "erase": which question is showing.
    property string asking
    property string message

    function ask(what: string) {
        page.asking = what;
        page.message = "";
        keep.forceActiveFocus();
    }

    function goBack(): bool {
        if (page.asking.length > 0) {
            page.asking = "";
            return true;
        }
        return false;
    }

    objectName: "reset"

    Connections {
        function onDone(what: string) {
            if (what === "factory-reset") {
                page.power.restart();
            }
        }
        function onFailed(what: string, reason: string) {
            console.warn("reset page:", what, reason);
            page.asking = "";
            page.message = KI18n.i18n("That didn't work. Try again.");
        }

        target: page.box
    }

    Label {
        elide: Text.ElideNone
        objectName: "message"
        text: page.message
        visible: text.length > 0
        width: parent.width
        wrapMode: Text.Wrap
    }

    ListRow {
        detail: KI18n.i18n("Appearance, remotes, keyboard and the home screen's order. Apps and their data stay")
        objectName: "resetSettings"
        text: KI18n.i18n("Reset my settings")
        visible: page.asking.length === 0
        width: parent.width

        onClicked: page.ask("settings")
    }

    ListRow {
        detail: KI18n.i18n("Erases apps, accounts, networks and settings. Hearth itself stays")
        enabled: !page.box.busy
        objectName: "factoryReset"
        text: KI18n.i18n("Factory reset")
        visible: page.asking.length === 0
        width: parent.width

        onClicked: page.ask("erase")
    }

    Label {
        elide: Text.ElideNone
        text: page.asking === "erase" ? KI18n.i18n("Erase everything on this box? The box restarts and starts over as new. This can't be undone.") : KI18n.i18n("Reset your settings? The box restarts with Hearth's usual settings.")
        visible: page.asking.length > 0
        width: parent.width
        wrapMode: Text.Wrap
    }

    Button {
        id: keep

        objectName: "keep"
        text: page.asking === "erase" ? KI18n.i18n("Keep everything") : KI18n.i18n("Keep my settings")
        visible: page.asking.length > 0

        onClicked: page.asking = ""
    }

    Button {
        enabled: !page.box.busy
        objectName: "confirm"
        text: page.asking === "erase" ? KI18n.i18n("Erase and restart") : KI18n.i18n("Reset and restart")
        visible: page.asking.length > 0

        onClicked: {
            if (page.asking === "erase") {
                page.box.change("factory-reset");
            } else if (page.recovery.resetSettings()) {
                page.power.restart();
            } else {
                page.asking = "";
                page.message = KI18n.i18n("That didn't work. Try again.");
            }
        }
    }
}
