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
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

ColumnLayout {
    id: root

    property string appVersion: ""
    property bool isApplyEdwin: true
    property bool isApplyLeland: true
    property bool isRemapPercussion: true
    property NavigationPanel navigationPanel: NavigationPanel {
        accessible.role: MUAccessible.Dialog
        name: "MigrationContentPanel"
    }

    signal isApplyEdwinChangeRequested(bool applyEdwin)
    signal isApplyLelandChangeRequested(bool applyLeland)
    signal isRemapPercussionChangeRequested(bool remapPercussion)

    function activateNavigation() {
        applyBtn.navigation.requestActive();
        accessibleInfo.readInfo();
    }

    spacing: 24

    AccessibleItem {
        id: accessibleInfo

        function readInfo() {
            accessibleInfo.ignored = false;
            accessibleInfo.focused = true;
        }
        function resetFocus() {
            accessibleInfo.ignored = true;
            accessibleInfo.focused = false;
        }

        accessibleParent: root.navigationPanel.accessible
        name: headerTitle.text + ". " + headerSubtitle.text + " " + applyBtn.text
        role: MUAccessible.Button
        visualItem: root
    }
    ColumnLayout {
        id: header

        spacing: 8

        StyledTextLabel {
            id: headerTitle

            font: ui.theme.tabBoldFont
            text: qsTrc("project/migration", "This file was last saved in MuseScore %1").arg(root.appVersion)
        }
        StyledTextLabel {
            id: headerSubtitle

            text: qsTrc("project/migration", "Select the engraving improvements you would like to apply to your score")
        }
    }
    Rectangle {
        id: imageRect

        Layout.fillWidth: true
        border.color: ui.theme.strokeColor
        border.width: 1
        color: "#F9F9F9"
        height: 178
        radius: 10

        Image {
            anchors.centerIn: parent
            fillMode: Image.PreserveAspectFit
            height: 158
            source: "migration.png"
        }
    }
    ColumnLayout {
        id: checkboxes

        spacing: 8

        CheckBox {
            id: lelandOption

            checked: root.isApplyLeland
            navigation.panel: root.navigationPanel
            navigation.row: 1
            text: qsTrc("project/migration", "Our new notation font, Leland")

            onClicked: {
                root.isApplyLelandChangeRequested(!checked);
            }
        }
        CheckBox {
            id: edwinOption

            checked: root.isApplyEdwin
            navigation.panel: root.navigationPanel
            navigation.row: 2
            text: qsTrc("project/migration", "Our new text font, Edwin")

            onClicked: {
                root.isApplyEdwinChangeRequested(!checked);
            }
        }
        CheckBox {
            id: percussionOption

            checked: root.isRemapPercussion
            navigation.panel: root.navigationPanel
            navigation.row: 3
            text: qsTrc("project/migration", "Our new notation and sound mapping for MDL percussion")

            onClicked: {
                root.isRemapPercussionChangeRequested(!checked);
            }
        }
    }
    ColumnLayout {
        id: info

        spacing: 12

        StyledTextLabel {
            id: affectedLabel

            text: qsTrc("project/migration",
                        "Please note: score layouts will be affected by improvements to MuseScore Studio")
        }
    }
}
