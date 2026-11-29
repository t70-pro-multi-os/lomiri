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
import Lomiri.Components 1.3
import "../Components"
import "../Greeter" as Greeter

/* The home screen on the desktop area: the apps and folders the user put
 * there (HomeScreenModel), in pages of a grid sized for the screen, a clock
 * and a search field at the top of the first page. Tap starts an app, long
 * press gives a menu and lets the icon be dragged to another cell, onto an
 * app (a folder of both), onto a folder, or to the next page. Swiping up
 * opens the app drawer, as on Android. */
Item {
    id: root

    property var model: null
    // Above app windows (the home button in staged mode): its own wallpaper.
    property bool overlay: false
    property url background
    // The part of the screen not under the panel or a locked launcher.
    property real contentX: 0
    property real contentY: 0
    property bool interactive: true

    signal appRequested(string appId)
    signal drawerRequested(bool focusSearch)
    signal appInfoRequested(string appId)

    readonly property real cellWidth: grid.width / Math.max(1, columns)
    readonly property real cellHeight: grid.height / Math.max(1, rows)
    readonly property int columns: Math.max(3, Math.min(8, Math.floor(grid.width / units.gu(11))))
    readonly property int rows: Math.max(2, Math.min(8, Math.floor(grid.height / units.gu(12.5))))
    readonly property alias currentPage: pages.currentIndex
    readonly property alias dragging: priv.dragging

    Binding { target: root.model; property: "columns"; value: root.columns; when: root.model && grid.width > 0 }
    Binding { target: root.model; property: "rows"; value: root.rows; when: root.model && grid.height > 0 }

    function closePopups() {
        menu.close();
        folderView.close();
    }

    onVisibleChanged: if (!visible) closePopups()

    Wallpaper {
        id: wallpaper
        anchors.fill: parent
        source: root.background
        visible: root.overlay
    }

    QtObject {
        id: priv
        property bool dragging: false
        property int dragIndex: -1
        property string dragIcon: ""
        property bool dragIsFolder: false
        property var dragFolderApps: []
        property point dragPos: Qt.point(0, 0)

        function cellAt(x, y) {
            var p = grid.mapFromItem(root, x, y);
            var column = Math.floor(p.x / root.cellWidth);
            var row = Math.floor(p.y / root.cellHeight);
            if (column < 0 || column >= root.columns || row < 0 || row >= root.rows)
                return null;
            return { "page": pages.currentIndex, "row": row, "column": column };
        }

        function startDrag(index, icon, isFolder, folderApps, x, y) {
            menu.close();
            dragIndex = index;
            dragIcon = icon;
            dragIsFolder = isFolder;
            dragFolderApps = folderApps;
            dragPos = Qt.point(x, y);
            dragging = true;
        }

        function moveDrag(x, y) {
            dragPos = Qt.point(x, y);
            var g = grid.mapFromItem(root, x, y);
            var edge = units.gu(2);
            if (g.x < edge && pages.currentIndex > 0) {
                flipTimer.direction = -1;
                if (!flipTimer.running) flipTimer.start();
            } else if (g.x > grid.width - edge) {
                flipTimer.direction = 1;
                if (!flipTimer.running) flipTimer.start();
            } else {
                flipTimer.stop();
            }
        }

        function endDrag(x, y) {
            flipTimer.stop();
            var cell = cellAt(x, y);
            var index = dragIndex;
            dragging = false;
            dragIndex = -1;
            // Later: the move resets the model, which destroys the icon whose
            // release handler calls this.
            if (cell && root.model)
                Qt.callLater(function() { root.model.moveTo(index, cell.page, cell.row, cell.column); });
        }
    }

    ListModel {
        id: pageModel
    }

    function syncPages() {
        var wanted = Math.max(1, (root.model ? root.model.pageCount : 1) + (priv.dragging ? 1 : 0));
        while (pageModel.count < wanted)
            pageModel.append({});
        while (pageModel.count > wanted)
            pageModel.remove(pageModel.count - 1);
        // The page shown went away (its last icon did): show the last one.
        if (pages.currentIndex >= pageModel.count || pages.contentX > (pageModel.count - 1) * pages.width + 1) {
            pages.currentIndex = pageModel.count - 1;
            pages.positionViewAtIndex(pages.currentIndex, ListView.Beginning);
        }
    }

    Component.onCompleted: syncPages()

    Connections {
        target: root.model
        function onPageCountChanged() { root.syncPages(); }
        // Apps installed or removed while an icon is dragged: the icon is
        // gone, and so is the drag.
        function onModelReset() { if (priv.dragging) { priv.dragging = false; priv.dragIndex = -1; } }
    }

    Connections {
        target: priv
        function onDraggingChanged() { root.syncPages(); }
    }

    onModelChanged: syncPages()

    Timer {
        id: flipTimer
        property int direction: 0
        interval: 700
        onTriggered: {
            var target = pages.currentIndex + direction;
            // One empty page past the last, to drop on.
            if (target >= 0 && target < pages.count)
                pages.currentIndex = target;
        }
    }

    Item {
        id: content
        anchors {
            fill: parent
            leftMargin: root.contentX + units.gu(1)
            topMargin: root.contentY + units.gu(1)
            rightMargin: units.gu(1)
            bottomMargin: units.gu(1)
        }

        // Clock, date and search: the head of the first page.
        Item {
            id: header
            anchors { left: parent.left; right: parent.right; top: parent.top }
            height: clock.height + units.gu(8)
            z: 1
            visible: pages.currentIndex === 0
            opacity: pages.contentX < pages.width ? 1 - pages.contentX / Math.max(1, pages.width) : 0

            AbstractButton {
                id: clock
                objectName: "homeClock"
                anchors { left: parent.left; top: parent.top; leftMargin: units.gu(1) }
                width: clockView.implicitWidth
                height: clockView.implicitHeight
                onClicked: Qt.openUrlExternally("alarm://")

                // The lock screen's clock: the time as the datetime indicator
                // formats it (12 or 24 hours, as the user set).
                Greeter.Clock {
                    id: clockView
                    visible: root.visible
                }
            }

            AbstractButton {
                id: searchButton
                objectName: "homeSearch"
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom
                          leftMargin: units.gu(1); rightMargin: units.gu(1); bottomMargin: units.gu(1) }
                height: units.gu(5)
                onClicked: root.drawerRequested(true)

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2
                    color: "#B3FFFFFF"
                }
                Icon {
                    id: searchIcon
                    name: "find"
                    anchors { left: parent.left; leftMargin: units.gu(2); verticalCenter: parent.verticalCenter }
                    width: units.gu(2.5)
                    height: width
                    color: "#5D5D5D"
                }
                Label {
                    anchors { left: searchIcon.right; leftMargin: units.gu(1); verticalCenter: parent.verticalCenter }
                    text: i18n.tr("Search apps…")
                    color: "#5D5D5D"
                }
            }
        }

        // The cells of a page, the same on every page.
        Item {
            id: grid
            anchors {
                left: parent.left
                right: parent.right
                top: header.bottom
                bottom: dots.top
            }
        }

        ListView {
            id: pages
            objectName: "homePages"
            anchors.fill: parent
            orientation: ListView.Horizontal
            snapMode: ListView.SnapOneItem
            highlightRangeMode: ListView.StrictlyEnforceRange
            boundsBehavior: Flickable.StopAtBounds
            interactive: !priv.dragging && root.interactive
            clip: true
            cacheBuffer: Math.max(0, width * 2)
            // While dragging, an empty page past the last to drop on. A
            // ListModel: changing a number model would recreate every page, the
            // dragged icon (which holds the touch) with them.
            model: pageModel

            delegate: Item {
                id: pageItem
                width: pages.width
                height: pages.height
                readonly property int pageIndex: index

                // Swiping up anywhere opens the app drawer.
                MouseArea {
                    anchors.fill: parent
                    property real startX
                    property real startY
                    onPressed: { startX = mouse.x; startY = mouse.y; menu.close(); }
                    onReleased: {
                        if (startY - mouse.y > units.gu(8) && Math.abs(mouse.x - startX) < units.gu(6))
                            root.drawerRequested(false);
                    }
                }

                Repeater {
                    model: root.model
                    delegate: HomeScreenIcon {
                        id: icon
                        objectName: model.page === pageItem.pageIndex ? "homeItem_" + (model.isFolder ? "folder_" + index : model.appId) : ""
                        visible: model.page === pageItem.pageIndex
                        x: grid.x + model.column * root.cellWidth
                        y: grid.y + model.row * root.cellHeight
                        width: root.cellWidth
                        height: root.cellHeight
                        name: model.name !== "" ? model.name : (model.isFolder ? i18n.tr("Folder") : "")
                        iconSource: model.icon
                        isFolder: model.isFolder
                        folderApps: model.folderApps

                        onClicked: {
                            if (model.isFolder)
                                folderView.open(index, model.name, model.folderApps);
                            else
                                root.appRequested(model.appId);
                        }
                        onPressAndHold: {
                            menu.open(icon, index, model.isFolder ? "" : model.appId, model.isFolder);
                        }
                        onDragStarted: {
                            var p = icon.mapToItem(root, x, y);
                            priv.startDrag(index, model.icon, model.isFolder, model.folderApps, p.x, p.y);
                        }
                        onDragMoved: {
                            var p = icon.mapToItem(root, x, y);
                            priv.moveDrag(p.x, p.y);
                        }
                        onDragEnded: {
                            var p = icon.mapToItem(root, x, y);
                            priv.endDrag(p.x, p.y);
                        }
                    }
                }
            }
        }

        Row {
            id: dots
            anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
            height: units.gu(2)
            spacing: units.gu(1)
            visible: pages.count > 1
            Repeater {
                model: pages.count
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: units.gu(1)
                    height: width
                    radius: width / 2
                    color: "white"
                    opacity: index === pages.currentIndex ? 1 : 0.4
                }
            }
        }

        Label {
            objectName: "homeEmptyHint"
            anchors.centerIn: grid
            width: grid.width * 0.8
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            visible: root.model !== null && root.model.count === 0
            text: i18n.tr("Long-press an app in the app drawer to add it to the home screen")
            color: "white"
            style: Text.Raised
            styleColor: "#40000000"
        }
    }

    // The icon under the finger while it is dragged.
    HomeScreenIcon {
        id: dragProxy
        visible: priv.dragging
        width: root.cellWidth
        height: root.cellHeight
        x: priv.dragPos.x - width / 2
        y: priv.dragPos.y - height / 2
        iconSource: priv.dragIcon
        isFolder: priv.dragIsFolder
        folderApps: priv.dragFolderApps
        showLabel: false
        scale: 1.15
        enabled: false
    }

    // Long-press menu.
    Item {
        id: menu
        anchors.fill: parent
        visible: false
        z: 10

        property int index: -1
        property string appId: ""
        property bool isFolder: false

        function open(item, index, appId, isFolder) {
            menu.index = index;
            menu.appId = appId;
            menu.isFolder = isFolder;
            var p = item.mapToItem(root, item.width / 2, item.height);
            box.x = Math.max(units.gu(1), Math.min(root.width - box.width - units.gu(1), p.x - box.width / 2));
            box.y = p.y + box.height > root.height - units.gu(1) ? item.mapToItem(root, 0, 0).y - box.height : p.y;
            visible = true;
        }
        function close() { visible = false; }

        MouseArea {
            anchors.fill: parent
            onPressed: menu.close()
        }

        Rectangle {
            id: box
            objectName: "homeMenu"
            width: units.gu(26)
            height: menuColumn.height
            radius: units.gu(1)
            color: theme.palette.normal.overlay
            border.color: theme.palette.normal.base

            Column {
                id: menuColumn
                width: parent.width
                HomeScreenMenuItem {
                    objectName: "homeMenuOpenFolder"
                    visible: menu.isFolder
                    text: i18n.tr("Open folder")
                    onClicked: {
                        var i = menu.index;
                        menu.close();
                        folderView.openIndex(i);
                    }
                }
                HomeScreenMenuItem {
                    objectName: "homeMenuAppInfo"
                    visible: !menu.isFolder
                    text: i18n.tr("App info")
                    onClicked: { var a = menu.appId; menu.close(); root.appInfoRequested(a); }
                }
                HomeScreenMenuItem {
                    objectName: "homeMenuRemove"
                    text: i18n.tr("Remove from home screen")
                    onClicked: { var i = menu.index; menu.close(); root.model.removeAt(i); }
                }
            }
        }
    }

    // An open folder: its name (editable) and its apps.
    Item {
        id: folderView
        objectName: "homeFolderView"
        anchors.fill: parent
        visible: false
        z: 9

        property int index: -1

        function open(index, name, apps) {
            folderView.index = index;
            folderName.text = name;
            folderGrid.model = apps;
            visible = true;
        }
        function openIndex(i) {
            var entry = root.model.get(i);
            open(i, entry.name || "", entry.folderApps || []);
        }
        function close() {
            if (visible && index >= 0 && folderName.text !== "")
                root.model.renameFolder(index, folderName.text);
            folderName.focus = false;
            visible = false;
            index = -1;
        }

        Connections {
            target: root.model
            // The folder changed (an app taken out): show it again, or close.
            function onModelReset() {
                if (!folderView.visible)
                    return;
                var entry = root.model.get(folderView.index);
                if (!entry.isFolder) { folderView.visible = false; return; }
                folderGrid.model = entry.folderApps;
            }
        }

        Rectangle {
            anchors.fill: parent
            color: "#80000000"
            MouseArea { anchors.fill: parent; onClicked: folderView.close() }
        }

        Rectangle {
            id: folderBox
            anchors.centerIn: parent
            width: Math.min(parent.width - units.gu(4), units.gu(48))
            height: folderName.height + folderGrid.height + units.gu(5)
            radius: units.gu(2)
            color: theme.palette.normal.overlay
            MouseArea { anchors.fill: parent } // keeps taps inside

            TextField {
                id: folderName
                objectName: "homeFolderName"
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: units.gu(2) }
                placeholderText: i18n.tr("Folder")
                horizontalAlignment: Text.AlignHCenter
                onAccepted: folderView.close()
            }

            GridView {
                id: folderGrid
                anchors { left: parent.left; right: parent.right; top: folderName.bottom
                          margins: units.gu(1); topMargin: units.gu(2) }
                interactive: false
                cellWidth: Math.floor(width / Math.max(1, Math.floor(width / units.gu(11))))
                cellHeight: units.gu(12)
                height: Math.ceil(count / Math.max(1, Math.floor(width / cellWidth))) * cellHeight
                delegate: HomeScreenIcon {
                    objectName: "homeFolderItem_" + modelData.appId
                    width: folderGrid.cellWidth
                    height: folderGrid.cellHeight
                    name: modelData.name
                    iconSource: modelData.icon
                    labelColor: theme.palette.normal.overlayText
                    dragEnabled: false
                    onClicked: { var a = modelData.appId; folderView.close(); root.appRequested(a); }
                    onPressAndHold: {
                        var i = folderView.index;
                        var appId = modelData.appId;
                        // Later: the folder's apps change under this icon.
                        Qt.callLater(function() { root.model.removeFromFolder(i, appId); });
                    }
                }
            }
        }
    }
}
