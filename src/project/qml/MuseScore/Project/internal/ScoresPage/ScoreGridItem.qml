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

FocusScope {
    id: root

    property bool isCreateNew: false
    property bool isNoResultsFound: false
    property string name: ""
    property alias navigation: navCtrl
    property string path: ""
    property bool showRemoveFromRecentFiles: false
    property string suffix: ""
    property string thumbnailUrl: ""
    property alias timeSinceModified: timeSinceModified.text

    signal clicked
    signal removeFromRecentFilesRequested(string scorePath)
    signal revealInFileBrowserRequested(string scorePath)

    function closeMenu() {
        contextMenu.closeMenu();
    }

    NavigationControl {
        id: navCtrl

        accessible.name: root.name
        name: root.name
        enabled: root.enabled && root.visible
        accessible.role: MUAccessible.Button

        onActiveChanged: function (active) {
            if (active) {
                root.forceActiveFocus();
            }
        }
        onTriggered: root.clicked()
    }
    MouseArea {
        id: rootMouseArea
        hoverEnabled: true

        acceptedButtons: Qt.LeftButton
        anchors.fill: parent
        enabled: root.enabled

        onClicked: {
            navCtrl.requestActiveByInteraction()

            root.clicked()
        }
    }
    Column {
        anchors.fill: parent
        spacing: 16

        Item {
            height: 224
            width: 172

            Item {
                id: thumbnail

                property int borderWidth: 0
                readonly property int radius: 3

                anchors.fill: parent
                opacity: 0.9

                states: [
                    State {
                        name: "NORMAL"
                        when: !rootMouseArea.containsMouse && !rootMouseArea.pressed

                        PropertyChanges {
                            target: thumbnail
                            borderWidth: ui.theme.borderWidth
                        }
                    },
                    State {
                        name: "HOVERED"
                        when: rootMouseArea.containsMouse && !rootMouseArea.pressed

                        PropertyChanges {
                            target: thumbnail
                            opacity: 1
                            borderWidth: 1
                        }
                    },
                    State {
                        name: "PRESSED"
                        when: rootMouseArea.pressed

                        PropertyChanges {
                            target: thumbnail
                            opacity: 0.5
                        }
                    }
                ]

                Loader {
                    id: loader

                    anchors.fill: parent
                    sourceComponent: {
                        if (root.isCreateNew) {
                            return createNewComp;
                        }

                        if (root.isNoResultsFound) {
                            return noResultFoundComp;
                        }

                        return scoreItemComp;
                    }
                    layer.enabled: ui.isEffectsAllowed

                    layer.effect: RoundedCornersEffect {
                        radius: thumbnail.radius
                    }
                }
                Rectangle {
                    anchors.fill: parent
                    color: "transparent"
                    radius: parent.radius

                    NavigationFocusBorder {
                        navigationCtrl: navCtrl
                        padding: 2
                    }
                    border.color: ui.theme.strokeColor
                    border.width: parent.borderWidth
                }
                EffectRectangularGlow {
                    anchors.fill: thumbnail
                    z: -1
                    glowRadius: 20
                    color: "#08000000"
                    cornerRadius: thumbnail.radius + glowRadius
                }
            }
            ScoreItemMenuButton {
                id: contextMenu

                readonly property bool isHovered: rootMouseArea.containsMouse || contextMenu.mouseArea.containsMouse || root.navigation.active || contextMenu.navigation.active || contextMenu.isMenuOpenedByButton
                anchors.top: parent.top
                anchors.topMargin: 8

                anchors.right: parent.right
                anchors.rightMargin: 8
                transparent: !contextMenu.isMenuOpenedByButton && !rootMouseArea.containsMouse
                isCreateNew: root.isCreateNew
                isNoResultsFound: root.isNoResultsFound
                showRemoveFromRecentFiles: root.showRemoveFromRecentFiles
                navigation.panel: root.navigation.panel
                navigation.row: root.navigation.row
                visible: contextMenu.menuModel.length > 0 && contextMenu.isHovered
                navigation.column: root.navigation.column + 1

                onOpenRequested: root.clicked()
                onRevealInFileBrowserRequested: root.revealInFileBrowserRequested(root.path)
                onRemoveFromRecentFilesRequested: root.removeFromRecentFilesRequested(root.path)
            }
        }
        Column {
            anchors.left: parent.left
            anchors.right: parent.right
            spacing: 4

            StyledTextLabel {
                anchors.horizontalCenter: parent.horizontalCenter
                font: ui.theme.largeBodyFont
                maximumLineCount: 1
                text: root.name
                width: parent.width
                wrapMode: Text.WrapAnywhere
            }
            StyledTextLabel {
                id: timeSinceModified

                anchors.horizontalCenter: parent.horizontalCenter
                font.capitalization: Font.AllUppercase
                visible: !root.isCreateNew && !root.isNoResultsFound
            }
        }
    }
    Component {
        id: createNewComp

        Rectangle {
            anchors.fill: parent
            color: "white"

            StyledIconLabel {
                anchors.centerIn: parent
                iconCode: IconCode.PLUS
                font.pixelSize: 50
                color: "black"
            }
        }
    }
    Component {
        id: noResultFoundComp

        Rectangle {
            anchors.fill: parent
            color: ui.theme.backgroundPrimaryColor

            StyledTextLabel {
                anchors.fill: parent
                text: qsTrc("global", "No results found")
            }
        }
    }
    Component {
        id: scoreItemComp

        ScoreThumbnail {
            path: root.path
            suffix: root.suffix
            thumbnailUrl: root.thumbnailUrl
        }
    }
}
