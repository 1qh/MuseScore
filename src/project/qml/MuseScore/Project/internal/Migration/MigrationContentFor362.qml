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
    property bool isRemapPercussion: true
    property NavigationPanel navigationPanel: NavigationPanel {
        accessible.role: MUAccessible.Dialog
        name: "MigrationPanel"
    }

    signal isRemapPercussionChangeRequested(bool remapPercussion)

    function activateNavigation() {
        applyBtn.navigation.requestActive();
        accessibleInfo.readInfo();
    }

    spacing: 16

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
    StyledTextLabel {
        id: headerTitle

        font: ui.theme.tabBoldFont
        text: qsTrc("project/migration", "This file was last saved in MuseScore %1").arg(root.appVersion)
    }
    StyledTextLabel {
        id: headerSubtitle

        Layout.fillHeight: true
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        text: qsTrc("project/migration",
                    "Please note that the appearance of your score will change due to improvements we have made to default settings for beaming, ties, slurs, system objects and horizontal spacing.")
        wrapMode: Text.WordWrap
    }
    CheckBox {
        id: percussionOption

        checked: root.isRemapPercussion
        navigation.panel: root.navigationPanel
        navigation.row: 1
        text: qsTrc("project/migration", "Use our new notation and sound mapping for MDL percussion")

        onClicked: {
            root.isRemapPercussionChangeRequested(!checked);
        }
    }
}
