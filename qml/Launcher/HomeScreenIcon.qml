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

/* An app or a folder in a home screen cell: icon (or the first four icons of
 * the folder) and name. Long press, then moving the finger, drags it. */
Item {
    id: root

    property string name: ""
    property string iconSource: ""
    property bool isFolder: false
    property var folderApps: []
    property bool showLabel: true
    property color labelColor: "white"
    property bool dragEnabled: true
    property bool dragged: false

    signal clicked()
    signal pressAndHold()
    signal dragStarted(real x, real y)
    signal dragMoved(real x, real y)
    signal dragEnded(real x, real y)

    readonly property real iconSize: Math.min(units.gu(7), width - units.gu(2), height - units.gu(5))

    opacity: dragged ? 0 : 1

    Column {
        anchors.centerIn: parent
        width: parent.width
        spacing: units.gu(0.5)

        Item {
            anchors.horizontalCenter: parent.horizontalCenter
            width: root.iconSize
            height: root.iconSize

            LomiriShape {
                id: appIcon
                visible: !root.isFolder
                anchors.fill: parent
                radius: "medium"
                borderSource: 'undefined'
                source: Image {
                    asynchronous: true
                    sourceSize.width: appIcon.width
                    source: root.isFolder ? "" : root.iconSource
                }
                sourceFillMode: LomiriShape.PreserveAspectCrop
            }

            Rectangle {
                visible: root.isFolder
                anchors.fill: parent
                radius: width / 4
                color: "#66FFFFFF"

                Grid {
                    anchors.centerIn: parent
                    columns: 2
                    spacing: units.gu(0.5)
                    Repeater {
                        model: root.isFolder ? Math.min(4, root.folderApps ? root.folderApps.length : 0) : 0
                        LomiriShape {
                            width: (root.iconSize - units.gu(2)) / 2
                            height: width
                            radius: "small"
                            borderSource: 'undefined'
                            source: Image {
                                asynchronous: true
                                sourceSize.width: units.gu(4)
                                source: root.folderApps[index].icon
                            }
                            sourceFillMode: LomiriShape.PreserveAspectCrop
                        }
                    }
                }
            }
        }

        Label {
            visible: root.showLabel
            width: parent.width - units.gu(1)
            anchors.horizontalCenter: parent.horizontalCenter
            horizontalAlignment: Text.AlignHCenter
            text: root.name
            fontSize: "small"
            color: root.labelColor
            style: root.labelColor == Qt.rgba(1, 1, 1, 1) ? Text.Raised : Text.Normal
            styleColor: "#60000000"
            elide: Text.ElideRight
            maximumLineCount: 2
            wrapMode: Text.WordWrap
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        property bool held: false
        property bool dragging: false
        property real pressX
        property real pressY

        onPressed: {
            held = false;
            dragging = false;
            preventStealing = false;
            pressX = mouse.x;
            pressY = mouse.y;
        }
        onPressAndHold: {
            held = true;
            // The page list must not take the finger now: it may drag the icon.
            preventStealing = true;
            root.pressAndHold();
        }
        onPositionChanged: {
            if (dragging) {
                root.dragMoved(mouse.x, mouse.y);
            } else if (held && root.dragEnabled
                       && Math.abs(mouse.x - pressX) + Math.abs(mouse.y - pressY) > units.gu(1.5)) {
                dragging = true;
                root.dragged = true;
                root.dragStarted(mouse.x, mouse.y);
            }
        }
        onReleased: {
            if (dragging) {
                root.dragged = false;
                root.dragEnded(mouse.x, mouse.y);
            }
            dragging = false;
            held = false;
            preventStealing = false;
        }
        onCanceled: {
            if (dragging) {
                root.dragged = false;
                // Back where it was: dropped outside every cell.
                root.dragEnded(-root.width * 10, -root.height * 10);
            }
            dragging = false;
            held = false;
            preventStealing = false;
        }
        onClicked: if (!held) root.clicked()
    }
}
