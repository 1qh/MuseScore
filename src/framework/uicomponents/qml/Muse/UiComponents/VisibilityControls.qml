/*
* SPDX-License-Identifier: GPL-3.0-only
* MuseScore-Studio-CLA-applies
*
* MuseScore Studio
* Music Composition & Notation
*
* Copyright (C) 2025 MuseScore Limited and others
*
* This program is free software: you can redistribute it and/or modify
* it under the terms of the GNU General Public License version 3 as
* published by the Free Software Foundation.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

RowLayout {
    id: root

    property alias canChangeVisibility: visibilityBox.enabled
    property int expandableDepth: 0
    property bool isExpandable: false
    property bool isExpanded: false
    property bool isRootControl: true
    property alias isVisible: visibilityBox.isVisible
    property bool makeRoomForExpandButton: root.expandableDepth !== 0
    required property NavigationPanel navigationPanel
    required property int navigationRow
    property bool showDashIcon: false
    property alias title: titleLabel.text
    property alias useVisibilityButton: visibilityBox.visible

    signal expandButtonClicked(var expand)
    signal settingsButtonClicked(var button)
    signal visibilityButtonClicked(var isVisibile)

    spacing: 2

    VisibilityBox {
        id: visibilityBox

        Layout.alignment: Qt.AlignLeft
        Layout.preferredWidth: width
        navigation.column: 1
        navigation.panel: root.navigationPanel
        navigation.row: root.navigationRow
        objectName: "VisibleBtn"

        onVisibleToggled: {
            root.visibilityButtonClicked(visibilityBox.isVisible);
        }
    }
    StyledIconLabel {
        id: dashIcon

        Layout.alignment: Qt.AlignCenter
        Layout.preferredWidth: visibilityBox.width
        iconCode: IconCode.MINUS
        opacity: root.isVisible ? 1 : 0.75
        visible: root.showDashIcon
    }
    Item {
        Layout.fillWidth: true
        Layout.leftMargin: 12 * root.expandableDepth
        height: childrenRect.height
        implicitWidth: expandButton.width + 4 + titleLabel.implicitWidth + 8

        FlatButton {
            id: expandButton

            anchors.left: parent.left
            enabled: expandButton.visible
            icon: root.isExpanded ? IconCode.SMALL_ARROW_DOWN : IconCode.SMALL_ARROW_RIGHT
            navigation.accessible.name: root.isExpanded ?
                                            //: Collapse a tree item
                                            qsTrc("global", "Collapse") :
                                            //: Expand a tree item
                                            qsTrc("global", "Expand")
            navigation.column: 2
            navigation.panel: root.navigationPanel
            navigation.row: root.navigationRow
            objectName: "ExpandBtn"
            transparent: true
            visible: root.isExpandable
            width: expandButton.visible || root.makeRoomForExpandButton ? expandButton.implicitWidth : 0

            onClicked: {
                root.expandButtonClicked(!root.isExpanded);
            }
        }
        StyledTextLabel {
            id: titleLabel

            anchors.left: expandButton.right
            anchors.leftMargin: 4
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: expandButton.verticalCenter
            font: root.isRootControl && root.isVisible ? ui.theme.bodyBoldFont : ui.theme.bodyFont
            horizontalAlignment: Text.AlignLeft
            opacity: root.isVisible ? 1 : 0.75
        }
    }
}
