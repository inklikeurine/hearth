// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.ki18n
import Hearth.Controls
import Hearth.System

// Box-wide: the version, when updates come and from where, and going back.
SettingsPage {
    id: page

    required property BoxSettings box
    required property Power power
    property string message
    property bool confirmingGoBack: false

    function when(date: date): string {
        return date.toLocaleString(Qt.locale(), Locale.ShortFormat);
    }
    function valid(date: date): bool {
        return !isNaN(date.getTime());
    }

    function goBack(): bool {
        if (page.confirmingGoBack) {
            page.confirmingGoBack = false;
            return true;
        }
        return page.closeChoice();
    }

    objectName: "updates"

    Connections {
        function onDone(what: string) {
            if (what === "go-back") {
                page.power.restart();
            } else if (what === "check-now") {
                page.message = KI18n.i18n("Checked. A new version, if there is one, installs now and Hearth restarts at a quiet moment.");
            } else {
                page.message = "";
            }
        }
        function onFailed(what: string, reason: string) {
            console.warn("updates page:", what, reason);
            page.message = KI18n.i18n("That didn't work. Try again.");
        }

        target: page.box
    }

    Label {
        elide: Text.ElideNone
        objectName: "status"
        text: {
            const lines = [KI18n.i18n("Hearth %1", page.box.version)];
            if (page.box.updatesOff) {
                lines.push(KI18n.i18n("Updates are off. This box gets no security fixes until you turn them back on."));
            } else if (page.valid(page.box.pausedUntil)) {
                lines.push(KI18n.i18n("Updates are paused until %1.", page.when(page.box.pausedUntil)));
            }
            if (page.valid(page.box.lastCheck)) {
                lines.push(KI18n.i18n("Last checked %1.", page.when(page.box.lastCheck)));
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

    Button {
        enabled: !page.box.busy && !page.box.updatesOff && !page.valid(page.box.pausedUntil)
        objectName: "check"
        text: KI18n.i18n("Check for updates now")
        visible: !page.confirmingGoBack

        onClicked: page.box.checkNow()
    }

    Choice {
        // A pause with more than a week left was a month's.
        current: page.box.updatesOff ? 3 : !page.valid(page.box.pausedUntil) ? 0 : page.box.pausedUntil - new Date() > 8 * 86400000 ? 2 : 1
        detail: KI18n.i18n("Paused updates start again by themselves")
        enabled: !page.box.busy
        objectName: "pause"
        options: [KI18n.i18n("On"), KI18n.i18n("Paused for a week"), KI18n.i18n("Paused for a month"), KI18n.i18n("Off until I turn them on")]
        text: KI18n.i18n("Updates")
        visible: !page.confirmingGoBack
        width: parent.width

        onChosen: index => page.box.change(["updates-on", "updates-pause-week", "updates-pause-month", "updates-off"][index])
    }

    TextBox {
        id: server

        label: KI18n.i18n("Update server (empty for Hearth's own)")
        objectName: "server"
        placeholderText: "https://"
        text: page.box.updateServer
        visible: !page.confirmingGoBack
        width: parent.width

        onAccepted: page.box.setUpdateServer(server.text)
    }

    Button {
        enabled: !page.box.busy && page.box.previousVersion.length > 0
        objectName: "goBack"
        text: page.box.previousVersion.length > 0 ? KI18n.i18n("Go back to Hearth %1", page.box.previousVersion) : KI18n.i18n("No earlier version to go back to")
        visible: !page.confirmingGoBack

        onClicked: {
            page.confirmingGoBack = true;
            keep.forceActiveFocus();
        }
    }

    Label {
        elide: Text.ElideNone
        text: KI18n.i18n("Go back to Hearth %1? The box restarts, and Hearth %2 is skipped from now on.", page.box.previousVersion, page.box.version)
        visible: page.confirmingGoBack
        width: parent.width
        wrapMode: Text.Wrap
    }

    Button {
        id: keep

        objectName: "keep"
        text: KI18n.i18n("Stay on Hearth %1", page.box.version)
        visible: page.confirmingGoBack

        onClicked: page.confirmingGoBack = false
    }

    Button {
        enabled: !page.box.busy
        objectName: "goBackNow"
        text: KI18n.i18n("Go back and restart")
        visible: page.confirmingGoBack

        onClicked: page.box.change("go-back")
    }
}
