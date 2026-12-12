// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import org.kde.ki18n
import Hearth.Controls
import Hearth.System

// Box-wide: SSH with keys from a USB stick, and more logs.
SettingsPage {
    id: page

    required property BoxSettings box
    property string message

    function goBack(): bool {
        if (page.box.foundKeys.length > 0) {
            page.box.change("ssh-keys-cancel");
            return true;
        }
        return page.closeChoice();
    }

    objectName: "developer"

    Connections {
        function onDone(what: string) {
            if (what === "ssh-keys-find") {
                page.message = KI18n.i18n("Let these keys in?");
                add.forceActiveFocus();
            } else if (what === "ssh-keys-add") {
                page.message = KI18n.i18n("Done. Log in with: ssh root@%1.local", page.box.boxName);
                findKeys.forceActiveFocus();
            } else if (what === "ssh-keys-cancel") {
                page.message = "";
                findKeys.forceActiveFocus();
            } else {
                page.message = "";
            }
        }
        function onFailed(what: string, reason: string) {
            console.warn("developer page:", what, reason);
            if (page.box.keySearch === "no-stick") {
                page.message = KI18n.i18n("No USB stick found. Put in a stick with your public key on it, then try again.");
            } else if (page.box.keySearch === "none") {
                page.message = KI18n.i18n("No public keys on the stick. Put your .pub file, or an authorized_keys file, in its top folder.");
            } else {
                page.message = KI18n.i18n("That didn't work. Try again.");
            }
        }

        target: page.box
    }

    Toggle {
        detail: KI18n.i18n("From the home network, with a key only")
        enabled: !page.box.busy
        objectName: "ssh"
        on: page.box.ssh
        text: KI18n.i18n("SSH")
        width: parent.width

        onSwitched: on => page.box.change(on ? "ssh-on" : "ssh-off")
    }

    Label {
        elide: Text.ElideNone
        objectName: "keys"
        text: page.box.sshKeys.length > 0 ? KI18n.i18n("Keys let in:") + "\n" + page.box.sshKeys.join("\n") : KI18n.i18n("No keys let in yet.")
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
        objectName: "found"
        text: page.box.foundKeys.join("\n")
        visible: page.box.foundKeys.length > 0
        width: parent.width
        wrapMode: Text.Wrap
    }

    Button {
        id: add

        enabled: !page.box.busy
        objectName: "addFound"
        primary: true
        text: KI18n.i18n("Let them in")
        visible: page.box.foundKeys.length > 0

        onClicked: page.box.change("ssh-keys-add")
    }

    Button {
        enabled: !page.box.busy
        objectName: "cancelFound"
        text: KI18n.i18n("Don't let them in")
        visible: page.box.foundKeys.length > 0

        onClicked: {
            page.message = "";
            page.box.change("ssh-keys-cancel");
        }
    }

    Button {
        id: findKeys

        enabled: !page.box.busy
        objectName: "findKeys"
        text: KI18n.i18n("Add keys from a USB stick")
        visible: page.box.foundKeys.length === 0

        onClicked: {
            page.message = "";
            page.box.change("ssh-keys-find");
        }
    }

    Button {
        enabled: !page.box.busy
        objectName: "removeKeys"
        text: KI18n.i18n("Remove all keys")
        visible: page.box.sshKeys.length > 0 && page.box.foundKeys.length === 0

        onClicked: page.box.change("ssh-keys-remove")
    }

    Toggle {
        detail: KI18n.i18n("The compositor's debug messages, from the next start")
        enabled: !page.box.busy
        objectName: "moreLogs"
        on: page.box.moreLogs
        text: KI18n.i18n("More logs")
        width: parent.width

        onSwitched: on => page.box.change(on ? "more-logs-on" : "more-logs-off")
    }
}
