/*
* SPDX-License-Identifier: GPL-3.0-only
* MuseScore-Studio-CLA-applies
*
* MuseScore Studio
* Music Composition & Notation
*
* Copyright (C) 2023 MuseScore Limited and others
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
import Muse.GraphicalEffects
import MuseScore.Project

ListItemBlank {
    id: root

    property real columnSpacing: 44
    property alias columns: columnsRepeater.model
    property real itemInset: 12
    required property var score
    property alias showBottomBorder: bottomBorder.visible
    property bool showRemoveFromRecentFiles: false
    property alias thumbnailComponent: thumbnailLoader.sourceComponent

    signal removeFromRecentFilesRequested(string scorePath)
    signal revealInFileBrowserRequested(string scorePath)

    focusBorder.anchors.bottomMargin: bottomBorder.visible ? bottomBorder.height : 0
    implicitHeight: 64
    navigation.accessible.name: root.score.name ?? ""

    navigation.onActiveChanged: {
        if (navigation.active) {
            root.scrollIntoView();
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: root.itemInset
        anchors.rightMargin: root.itemInset
        spacing: root.columnSpacing

        RowLayout {
            spacing: 24

            Loader {
                id: thumbnailLoader

                Layout.preferredHeight: 40
                Layout.preferredWidth: 30
                layer.enabled: ui.isEffectsAllowed
                sourceComponent: scoreThumbnailComp

                layer.effect: RoundedCornersEffect {
                    radius: 2
                }
            }
            Component {
                id: scoreThumbnailComp

                ScoreThumbnail {
                    path: root.score.path ?? ""
                    suffix: root.score.suffix ?? ""
                    thumbnailUrl: root.score.thumbnailUrl ?? ""
                }
            }
            StyledTextLabel {
                Layout.fillWidth: true
                font: ui.theme.largeBodyFont
                horizontalAlignment: Text.AlignLeft
                text: root.score.name ?? ""
            }
        }
        Repeater {
            id: columnsRepeater

            delegate: Loader {

                // These properties are here to give the delegate access to them
                readonly property ScoreListItem listItem: root
                readonly property int navigationColumnStart: 100 * (model.index + 1)
                readonly property NavigationPanel navigationPanel: root.navigation.panel
                readonly property int navigationRow: root.navigation.row
                readonly property var score: root.score

                Layout.preferredWidth: modelData.width(parent.width)
                sourceComponent: modelData.delegate
            }
        }
    }
    ScoreItemMenuButton {
        id: contextMenu

        readonly property bool isHovered: root.mouseArea.containsMouse || contextMenu.mouseArea.containsMouse
                                          || root.navigation.active || contextMenu.navigation.active
                                          || contextMenu.isMenuOpenedByButton

        anchors.right: parent.right
        anchors.rightMargin: root.itemInset

        // Drawn on top of the row instead of taking a spot in the RowLayout, so hover never shifts the columns
        anchors.verticalCenter: parent.verticalCenter
        height: 20
        isCreateNew: root.score.isCreateNew ?? false
        isNoResultsFound: root.score.isNoResultsFound ?? false
        navigation.column: 100 * (root.columns.length + 1) + 1
        navigation.panel: root.navigation.panel
        navigation.row: root.navigation.row
        showRemoveFromRecentFiles: root.showRemoveFromRecentFiles
        visible: contextMenu.isHovered
        width: 20
        z: 1

        onOpenRequested: root.clicked(null)
        onRemoveFromRecentFilesRequested: root.removeFromRecentFilesRequested(root.score.path ?? "")
        onRevealInFileBrowserRequested: root.revealInFileBrowserRequested(root.score.path ?? "")

        Connections {
            function onContentYChanged() {
                contextMenu.closeMenu();
            }

            target: root.ListView.view
        }
    }
    SeparatorLine {
        id: bottomBorder

        anchors.bottom: parent.bottom
    }
}
