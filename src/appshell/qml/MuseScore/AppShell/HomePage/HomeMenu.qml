/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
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

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

Item {
    id: root

    property string currentPageName: ""
    property bool iconsOnly: false

    signal selected(string name)

    NavigationSection {
        id: navSec
        name: "HomeMenuSection"

        enabled: root.enabled && root.visible
        order: 2
    }
    NavigationPanel {
        id: navPanel
        name: "HomeMenuPanel"
        enabled: root.enabled && root.visible
        section: navSec
        order: 1
        direction: NavigationPanel.Vertical

        accessible.name: qsTrc("appshell", "Home menu") + " " + navPanel.directionInfo
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        AccountInfoButton {
            Layout.fillWidth: true
            Layout.preferredHeight: 60
            Layout.topMargin: 20
            navigation.name: "AccountInfo"
            navigation.panel: navPanel
            navigation.row: 1
            visible: false
            checked: root.currentPageName === "account"
            iconOnly: root.iconsOnly

            onToggled: {
                root.selected("account")
            }
        }
        RadioButtonGroup {
            id: radioButtonList

            Layout.fillHeight: true
            Layout.fillWidth: true
            currentIndex: 0

            model: [
                {
                    "name": "scores",
                    "title": qsTranslate("appshell", "Scores"),
                    "iconCode": UiEngine.liteIcons.MUSIC_NOTES
                }
            ]
            orientation: ListView.Vertical
            spacing: 0

            delegate: PageTabButton {
                id: radioButtonDelegate

                required property int iconCode
                required property int index
                required property string name
                required title

                ButtonGroup.group: radioButtonList.radioButtonGroup
                checked: name === root.currentPageName
                iconOnly: root.iconsOnly
                leftPadding: spacing
                navigation.name: title
                navigation.panel: navPanel
                navigation.row: 2 + index
                orientation: Qt.Horizontal
                spacing: 30
                width: radioButtonList.width

                iconComponent: StyledIconLabel {
                    iconCode: radioButtonDelegate.iconCode
                }

                onToggled: {
                    radioButtonList.currentIndex = index
                    root.selected(name)
                }
            }
        }
    }
}
