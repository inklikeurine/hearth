// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.ki18n
import Hearth.Controls
import Hearth.System

// Box-wide: the time zone, chosen by area then place, the language, and the
// region, which says how dates and numbers are written.
SettingsPage {
    id: page

    required property TimeAndLanguage time
    property string message

    // "Europe/London" is Europe's London; "UTC" is an area with no places.
    readonly property list<string> areas: Array.from(new Set(page.time.timeZones.map(zone => zone.split("/")[0])))
    readonly property string area: page.time.timeZone.split("/")[0]
    readonly property list<string> places: page.time.timeZones.filter(zone => zone.startsWith(page.area + "/"))

    function placeName(zone: string): string {
        return zone.slice(zone.indexOf("/") + 1).replace(/_/g, " ").replace(/\//g, ", ");
    }

    objectName: "time"

    Connections {
        function onFailed(what: string, reason: string) {
            console.warn("time and language page:", what, reason);
            page.message = KI18n.i18n("That didn't work. Try again.");
        }

        target: page.time
    }

    Label {
        elide: Text.ElideNone
        objectName: "message"
        text: page.message
        visible: text.length > 0
        width: parent.width
        wrapMode: Text.Wrap
    }

    Choice {
        current: page.areas.indexOf(page.area)
        objectName: "area"
        options: page.areas
        text: KI18n.i18n("Time zone")
        width: parent.width

        onChosen: index => {
            const area = page.areas[index];
            // The area's first place, or the area itself when it has none.
            page.time.setTimeZone(page.time.timeZones.find(zone => zone.startsWith(area + "/")) ?? area);
        }
    }

    Choice {
        current: page.places.indexOf(page.time.timeZone)
        objectName: "place"
        options: page.places.map(zone => page.placeName(zone))
        text: KI18n.i18n("Place")
        visible: page.places.length > 0
        width: parent.width

        onChosen: index => page.time.setTimeZone(page.places[index])
    }

    Choice {
        current: page.time.locales.indexOf(page.time.language)
        detail: KI18n.i18n("From the next start")
        objectName: "language"
        options: page.time.localeNames
        text: KI18n.i18n("Language")
        width: parent.width

        onChosen: index => page.time.setLanguage(page.time.locales[index])
    }

    Choice {
        current: page.time.locales.indexOf(page.time.region)
        detail: KI18n.i18n("How dates and numbers are written, from the next start")
        objectName: "region"
        options: page.time.localeNames
        text: KI18n.i18n("Region")
        width: parent.width

        onChosen: index => page.time.setRegion(page.time.locales[index])
    }
}
