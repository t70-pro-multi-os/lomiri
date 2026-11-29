/*
 * Copyright (C) 2026 lexia lim
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

import QtQuick 2.15
import QtTest 1.0
import Lomiri.Components 1.3
import "../../../qml/Launcher"
import Lomiri.Launcher 0.1
import Lomiri.SelfTest 0.1

Item {
    id: root
    width: units.gu(100)
    height: units.gu(70)

    Rectangle {
        anchors.fill: parent
        color: LomiriColors.graphite
    }

    HomeScreenModel {
        id: homeModel
    }

    HomeScreen {
        id: home
        anchors.fill: parent
        model: homeModel
        contentY: units.gu(3)

        property string lastApp: ""
        property var drawerRequests: []
        property string lastInfo: ""
        onAppRequested: lastApp = appId
        onDrawerRequested: drawerRequests.push(focusSearch)
        onAppInfoRequested: lastInfo = appId
    }

    LomiriTestCase {
        id: testCase
        name: "HomeScreen"
        when: windowShown

        function init() {
            while (homeModel.count > 0)
                homeModel.removeAt(0);
            home.closePopups();
            home.lastApp = "";
            home.drawerRequests = [];
            home.lastInfo = "";
        }

        function item(appId) {
            var i = findChild(home, "homeItem_" + appId);
            verify(i, "no home item " + appId);
            return i;
        }

        function test_gridFitsTheScreen() {
            compare(homeModel.columns, home.columns);
            compare(homeModel.rows, home.rows);
            verify(home.columns >= 3 && home.rows >= 2);
        }

        function test_emptyHint() {
            var hint = findChild(home, "homeEmptyHint");
            tryCompare(hint, "visible", true);
            homeModel.addApp("dialer-app");
            tryCompare(hint, "visible", false);
        }

        function test_iconsInTheirCells() {
            homeModel.addApp("dialer-app");
            homeModel.addApp("camera-app");
            var dialer = item("dialer-app");
            var camera = item("camera-app");
            tryCompare(dialer, "visible", true);
            compare(camera.x - dialer.x, home.cellWidth);
            compare(dialer.y, camera.y);
        }

        function test_tapStartsTheApp() {
            homeModel.addApp("gallery-app");
            var gallery = item("gallery-app");
            waitForRendering(home);
            tap(gallery);
            tryCompare(home, "lastApp", "gallery-app");
        }

        function test_longPressMenu() {
            homeModel.addApp("camera-app");
            var camera = item("camera-app");
            waitForRendering(home);
            mousePress(camera);
            var menuBox = findChild(home, "homeMenu");
            tryCompare(menuBox.parent, "visible", true);
            mouseRelease(camera);
            tap(findChild(home, "homeMenuAppInfo"));
            compare(home.lastInfo, "camera-app");

            mousePress(camera);
            tryCompare(menuBox.parent, "visible", true);
            mouseRelease(camera);
            tap(findChild(home, "homeMenuRemove"));
            tryCompare(homeModel, "count", 0);
            verify(!homeModel.contains("camera-app"));
        }

        function test_dragOntoAnAppMakesAFolder() {
            homeModel.addApp("dialer-app");
            homeModel.addApp("camera-app");
            var dialer = item("dialer-app");
            var camera = item("camera-app");
            waitForRendering(home);

            var from = camera.mapToItem(home, camera.width / 2, camera.height / 2);
            var to = dialer.mapToItem(home, dialer.width / 2, dialer.height / 2);
            mousePress(home, from.x, from.y);
            tryCompare(findChild(home, "homeMenu").parent, "visible", true);
            // Moving the held finger closes the menu and drags.
            mouseMove(home, from.x - units.gu(3), from.y, 50);
            tryCompare(home, "dragging", true);
            compare(findChild(home, "homeMenu").parent.visible, false);
            mouseMove(home, to.x, to.y, 50);
            mouseRelease(home, to.x, to.y);
            tryCompare(home, "dragging", false);
            tryCompare(homeModel, "count", 1);
            compare(homeModel.get(0).isFolder, true);
            compare(homeModel.get(0).folderApps.length, 2);
        }

        function test_dragToAFreeCell() {
            homeModel.addApp("dialer-app");
            var dialer = item("dialer-app");
            waitForRendering(home);
            var from = dialer.mapToItem(home, dialer.width / 2, dialer.height / 2);
            mousePress(home, from.x, from.y);
            tryCompare(findChild(home, "homeMenu").parent, "visible", true);
            mouseMove(home, from.x + units.gu(3), from.y, 50);
            tryCompare(home, "dragging", true);
            mouseMove(home, from.x + home.cellWidth * 2, from.y + home.cellHeight, 50);
            mouseRelease(home, from.x + home.cellWidth * 2, from.y + home.cellHeight);
            tryCompare(home, "dragging", false);
            tryCompareFunction(function() { return homeModel.get(0).column; }, 2);
            compare(homeModel.get(0).row, 1);
        }

        function test_folderOpensAndRenames() {
            homeModel.addApp("dialer-app");
            homeModel.addApp("camera-app");
            homeModel.moveTo(1, 0, 0, 0);
            tryCompare(homeModel, "count", 1);
            var folder = findChild(home, "homeItem_folder_0");
            verify(folder);
            waitForRendering(home);
            tap(folder);
            var folderView = findChild(home, "homeFolderView");
            tryCompare(folderView, "visible", true);
            verify(findChild(folderView, "homeFolderItem_dialer-app"));

            var name = findChild(folderView, "homeFolderName");
            name.text = "Phone";
            tap(folderView, units.gu(1), units.gu(1)); // outside the box
            tryCompare(folderView, "visible", false);
            compare(homeModel.get(0).name, "Phone");

            // Starting an app from the folder closes it.
            tap(findChild(home, "homeItem_folder_0"));
            tryCompare(folderView, "visible", true);
            waitForRendering(folderView);
            tap(findChild(folderView, "homeFolderItem_camera-app"));
            tryCompare(home, "lastApp", "camera-app");
            tryCompare(folderView, "visible", false);
        }

        function test_searchAndSwipeUpOpenTheDrawer() {
            tap(findChild(home, "homeSearch"));
            compare(home.drawerRequests.length, 1);
            compare(home.drawerRequests[0], true);

            touchFlick(home, home.width / 2, home.height * 0.8, home.width / 2, home.height * 0.3);
            tryCompare(home.drawerRequests, "length", 2);
            compare(home.drawerRequests[1], false);
        }

        function test_pages() {
            var perPage = home.columns * home.rows;
            var ids = [];
            for (var i = 0; i <= perPage; i++) {
                ids.push("app" + i);
                homeModel.addApp("app" + i);
            }
            compare(homeModel.pageCount, 2);
            var last = item("app" + perPage);
            compare(last.visible, true); // on its page, which is the second
            var pages = findChild(home, "homePages");
            compare(pages.count, 2);
            touchFlick(home, home.width * 0.8, home.height / 2, home.width * 0.1, home.height / 2);
            tryCompare(pages, "currentIndex", 1);
        }
    }
}
