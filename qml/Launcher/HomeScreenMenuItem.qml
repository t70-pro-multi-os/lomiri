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

// A row of the home screen's and the app drawer's long-press menus.
AbstractButton {
    id: root
    property string text: ""
    width: parent ? parent.width : units.gu(26)
    height: visible ? units.gu(6) : 0

    Rectangle {
        anchors.fill: parent
        color: root.pressed ? theme.palette.highlighted.overlay : "transparent"
        radius: units.gu(1)
    }
    Label {
        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter
                  leftMargin: units.gu(2); rightMargin: units.gu(2) }
        text: root.text
        color: theme.palette.normal.overlayText
        elide: Text.ElideRight
    }
}
