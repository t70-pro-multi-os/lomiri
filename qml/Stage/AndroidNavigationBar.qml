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

// Android's three-button navigation bar under a Waydroid app window: Back
// (the app's), Home (the app drawer) and Recents (the spread). Drawn, not
// from a font, so it looks the same with any.
Rectangle {
    id: root
    color: "#111111"

    signal backClicked()
    signal homeClicked()
    signal recentsClicked()

    readonly property real glyph: units.gu(2)

    Row {
        anchors.centerIn: parent
        spacing: units.gu(10)

        AbstractButton {
            objectName: "androidBack"
            width: units.gu(6); height: root.height
            onClicked: root.backClicked()
            Canvas {
                id: backGlyph
                anchors.centerIn: parent
                width: root.glyph; height: root.glyph
                onPaint: {
                    var ctx = getContext("2d");
                    ctx.reset();
                    ctx.strokeStyle = "white";
                    ctx.lineWidth = units.dp(2);
                    ctx.lineJoin = "round";
                    ctx.beginPath();
                    ctx.moveTo(width - ctx.lineWidth, ctx.lineWidth);
                    ctx.lineTo(ctx.lineWidth, height / 2);
                    ctx.lineTo(width - ctx.lineWidth, height - ctx.lineWidth);
                    ctx.closePath();
                    ctx.stroke();
                }
            }
        }

        AbstractButton {
            objectName: "androidHome"
            width: units.gu(6); height: root.height
            onClicked: root.homeClicked()
            Rectangle {
                anchors.centerIn: parent
                width: root.glyph; height: root.glyph
                radius: width / 2
                color: "transparent"
                border { color: "white"; width: units.dp(2) }
            }
        }

        AbstractButton {
            objectName: "androidRecents"
            width: units.gu(6); height: root.height
            onClicked: root.recentsClicked()
            Rectangle {
                anchors.centerIn: parent
                width: root.glyph * 0.85; height: root.glyph * 0.85
                radius: units.dp(2)
                color: "transparent"
                border { color: "white"; width: units.dp(2) }
            }
        }
    }
}
