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
