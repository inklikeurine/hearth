// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.ki18n
import Hearth.Controls
import Hearth.System
import Hearth.Theme

// One row at the top right: the network, the bell, power and the profile's
// picture, then the clock and date at the far right. The profile shows as its
// picture, never its name (the lead, 2026-11-26).
FocusScope {
    id: bar

    // The region's long date, short: no year, short day and month names.
    readonly property string dateFormat: Qt.locale().dateFormat(Locale.LongFormat).replace(/[\s,./-]*y+[\s,./-]*/, " ").replace("dddd", "ddd").replace("MMMM", "MMM").replace(/^[\s,./-]+|[\s,./-]+$/g, "")
    // NetworkState's value, so a test can show every one.
    property int network: NetworkState.Unknown
    // NetworkState's internet.
    property bool internet: true
    // Saved already cut to a circle, so it's shown as it is.
    property url profilePicture
    // For screen readers only.
    property string profileName
    property bool resting: false
    property int unseen: 0

    signal bellPressed
    signal powerPressed

    implicitHeight: row.implicitHeight
    implicitWidth: row.implicitWidth

    BurnInGuard {
        anchors.fill: parent
        resting: bar.resting

        Row {
            id: row

            spacing: Theme.tokens.sizes.gap

            Icon {
                Accessible.ignored: false
                Accessible.name: {
                    switch (bar.network) {
                    case NetworkState.Wired:
                        return bar.internet ? KI18n.i18n("Connected by cable") : KI18n.i18n("Connected by cable, no internet");
                    case NetworkState.Wifi:
                        return bar.internet ? KI18n.i18n("Connected by Wi-Fi") : KI18n.i18n("Connected by Wi-Fi, no internet");
                    default:
                        return KI18n.i18n("Not connected");
                    }
                }
                Accessible.role: Accessible.Graphic
                anchors.verticalCenter: parent.verticalCenter
                name: {
                    switch (bar.network) {
                    case NetworkState.Wired:
                        return "wired";
                    case NetworkState.Wifi:
                        return "wifi";
                    default:
                        return "none";
                    }
                }
                objectName: "network"
                visible: bar.network !== NetworkState.Unknown
            }

            // The icon's name says it for screen readers.
            Label {
                Accessible.ignored: true
                anchors.verticalCenter: parent.verticalCenter
                elide: Text.ElideNone
                objectName: "noInternet"
                text: KI18n.i18n("No internet")
                visible: !bar.internet && (bar.network === NetworkState.Wired || bar.network === NetworkState.Wifi)
            }

            IconButton {
                id: bell

                KeyNavigation.right: power
                badge: bar.unseen
                focus: true
                iconName: "bell"
                objectName: "bell"
                text: KI18n.i18n("Notifications")

                onClicked: bar.bellPressed()
            }

            IconButton {
                id: power

                iconName: "power"
                objectName: "power"
                text: KI18n.i18n("Power")

                onClicked: bar.powerPressed()
            }

            Item {
                Accessible.name: KI18n.i18n("Profile: %1", bar.profileName)
                Accessible.role: Accessible.Graphic
                anchors.verticalCenter: parent.verticalCenter
                height: power.height
                objectName: "profile"
                visible: bar.profileName.length > 0
                width: power.height

                Image {
                    id: picture

                    anchors.fill: parent
                    fillMode: Image.PreserveAspectFit
                    objectName: "picture"
                    source: bar.profilePicture
                    sourceSize.height: height
                    sourceSize.width: width
                    visible: picture.status === Image.Ready
                }

                Icon {
                    anchors.centerIn: parent
                    name: "profile"
                    visible: !picture.visible
                }
            }

            Clock {
                id: clock

                anchors.verticalCenter: parent.verticalCenter
                objectName: "clock"
            }

            Label {
                Accessible.name: clock.now.toLocaleDateString(Qt.locale(), Locale.LongFormat)
                anchors.verticalCenter: parent.verticalCenter
                color: Theme.tokens.colors.textDim
                elide: Text.ElideNone
                objectName: "date"
                text: Qt.formatDate(clock.now, bar.dateFormat)
            }
        }
    }
}
