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

    spacing: 24

    property string appVersion: ""
    property bool isApplyLeland: true
    property bool isApplyEdwin: true
    property bool isRemapPercussion: true
    property NavigationPanel navigationPanel: NavigationPanel {
        name: "MigrationContentPanel"
        accessible.role: MUAccessible.Dialog
    }

    signal isApplyEdwinChangeRequested(bool applyEdwin)
    signal isApplyLelandChangeRequested(bool applyLeland)
    signal isRemapPercussionChangeRequested(bool remapPercussion)

    function activateNavigation() {
        applyBtn.navigation.requestActive();
        accessibleInfo.readInfo();
    }

    AccessibleItem {
        id: accessibleInfo

        accessibleParent: root.navigationPanel.accessible
        visualItem: root
        role: MUAccessible.Button
        name: headerTitle.text + ". " + headerSubtitle.text + " " + applyBtn.text

        function readInfo() {
            accessibleInfo.ignored = false
            accessibleInfo.focused = true
        }
        function resetFocus() {
            accessibleInfo.ignored = true
            accessibleInfo.focused = false
        }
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
        border.width: 1
        border.color: UiEngine.liteTheme.strokeColor
        color: "#F9F9F9"
        height: 178
        radius: 10

        Layout.fillWidth: true

        Image {
            source: "migration.png"
            height: 158
            fillMode: Image.PreserveAspectFit
            anchors.centerIn: parent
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
            text: qsTranslate("project/migration", "Our new notation font, Leland")

            onClicked: {
                root.isApplyLelandChangeRequested(!checked)
            }
        }
        CheckBox {
            id: edwinOption

            checked: root.isApplyEdwin

            navigation.panel: root.navigationPanel
            navigation.row: 2
            text: qsTranslate("project/migration", "Our new text font, Edwin")

            onClicked: {
                root.isApplyEdwinChangeRequested(!checked)
            }
        }
        CheckBox {
            id: percussionOption

            checked: root.isRemapPercussion

            navigation.panel: root.navigationPanel
            navigation.row: 3
            text: qsTranslate("project/migration", "Our new notation and sound mapping for MDL percussion")

            onClicked: {
                root.isRemapPercussionChangeRequested(!checked)
            }
        }
    }
    ColumnLayout {
        id: info
        spacing: 12

        StyledTextLabel {
            id: affectedLabel

            text: qsTranslate("project/migration",
                              "Please note: score layouts will be affected by improvements to MuseScore Studio")
        }
    }
}
