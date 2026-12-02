// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.ki18n
import Hearth.Controls

// The on-screen keyboard. The gamepad wheel isn't offered: it still needs its
// own design.
SettingsPage {
    id: page

    readonly property list<string> layouts: ["qwerty", "alphabet", "row"]

    Choice {
        current: Math.max(0, page.layouts.indexOf(page.settings.keyboardLayout))
        objectName: "layout"
        options: [KI18n.i18n("QWERTY"), KI18n.i18n("A to Z"), KI18n.i18n("One row")]
        text: KI18n.i18n("Layout")
        width: parent.width

        onChosen: index => page.settings.keyboardLayout = page.layouts[index]
    }
}
