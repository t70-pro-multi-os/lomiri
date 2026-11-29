/*
 * Copyright (C) 2026 UBports Foundation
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
import Utils 0.1

// The panel's keyboard button: brings the on-screen keyboard up for the
// focused window, also one that never asks for it (an X11 program, a game),
// and puts it away again; like the touch keyboard button of a taskbar or the
// keyboard key of a navigation bar.
AbstractButton {
    id: root

    property bool shown: false
    readonly property bool active: OnScreenKeyboard.visible || OnScreenKeyboard.requested

    width: shown ? units.gu(4) : 0
    opacity: shown ? 1 : 0
    visible: opacity > 0
    enabled: shown
    Behavior on opacity { LomiriNumberAnimation { duration: LomiriAnimation.SnapDuration } }

    Accessible.name: i18n.tr("On-screen keyboard")

    onClicked: OnScreenKeyboard.toggle()

    Rectangle {
        anchors {
            fill: parent
            topMargin: units.dp(2)
            bottomMargin: units.dp(2)
        }
        radius: units.gu(0.5)
        color: theme.palette.normal.backgroundText
        opacity: root.pressed ? 0.2 : (root.active ? 0.12 : 0)
    }

    Icon {
        anchors.centerIn: parent
        height: Math.min(units.gu(2), root.height - units.dp(4))
        width: height
        name: "input-keyboard-symbolic"
        color: theme.palette.normal.backgroundText
    }
}
