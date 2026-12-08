// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import Hearth.Shell

TestCase {
    id: testCase

    function test_notificationsOpenOppositeTheMenu() {
        const window = createTemporaryObject(mainWindow, testCase);
        const settings = findChild(window, "shellSettings");
        const list = findChild(window, "notificationList");
        compare(list.edge, Qt.RightEdge);
        settings.menuOnRight = true;
        compare(list.edge, Qt.LeftEdge);
        settings.menuOnRight = false;
        compare(list.edge, Qt.RightEdge);
    }

    // The pop-up and the status row share the top right corner.
    function test_popupLeavesTheBellUncovered() {
        const window = createTemporaryObject(mainWindow, testCase);
        const bell = findChild(window, "bell");
        const popup = findChild(window, "notificationPopup");
        popup.show("App", "Summary", "Body");
        // Both windows cover the whole screen from its top left corner.
        const bellArea = bell.mapToItem(null, 0, 0, bell.width, bell.height);
        const popupArea = popup.mapToItem(null, 0, 0, popup.width, popup.height);
        verify(popupArea.y >= bellArea.y + bellArea.height, "pop-up top " + popupArea.y + ", bell bottom " + (bellArea.y + bellArea.height));
    }

    function test_windowOpens() {
        const window = createTemporaryObject(mainWindow, testCase);
        verify(window !== null);
        compare(window.visible, true);
    }

    name: "Main"

    Component {
        id: mainWindow

        Main {}
    }
}
