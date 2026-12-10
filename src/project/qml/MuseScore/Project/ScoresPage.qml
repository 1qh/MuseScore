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
import MuseScore.Project

import "internal/ScoresPage"

FocusScope {
    id: root

    property string subSection: ""

    signal subSectionApplied

    function applySubSection() {
        switch (root.subSection) {
        case "newAndRecent":
            scoresPageModel.tabIndex = 0;
            break;
        default:
            return;
        }

        root.subSectionApplied();
    }

    Component.onCompleted: {
        applySubSection();
        tabBar.completed = true;
    }
    onSubSectionChanged: applySubSection()

    QtObject {
        id: prv

        readonly property int sideMargin: 46
    }
    NavigationSection {
        id: navSec
        name: "RecentScores"

        enabled: root.enabled && root.visible
        order: 3

        onActiveChanged: {
            if (navSec.active) {
                root.forceActiveFocus()
            }
        }
    }
    ScoresPageModel {
        id: scoresPageModel

        onTabIndexChanged: {
            tabBar.currentIndex = 0;
        }
    }
    Rectangle {
        id: background

        anchors.fill: parent
        color: ui.theme.backgroundSecondaryColor
    }
    RowLayout {
        id: topLayout
        anchors.topMargin: prv.sideMargin

        anchors.left: parent.left
        anchors.leftMargin: prv.sideMargin
        anchors.right: parent.right
        anchors.rightMargin: prv.sideMargin
        anchors.top: parent.top
        spacing: 12

        NavigationPanel {
            id: navSearchPanel

            accessible.name: qsTranslate("project", "Scores")
            enabled: topLayout.enabled && topLayout.visible
            name: "HomeScoresSearch"
            order: 1
            section: navSec
        }
        StyledTextLabel {
            id: pageTitle

            Layout.fillWidth: true
            text: qsTrc("project", "Scores")
            font: ui.theme.titleBoldFont
            horizontalAlignment: Text.AlignLeft
        }
        SearchField {
            id: searchField

            Layout.preferredWidth: 220
            accessible.name: qsTranslate("project", "Search recent scores")
            navigation.name: "Scores Search"
            navigation.order: 1
            navigation.panel: navSearchPanel
        }
    }
    RowLayout {
        id: controlsRow
        anchors.topMargin: prv.sideMargin

        anchors.left: parent.left
        anchors.leftMargin: prv.sideMargin
        anchors.right: parent.right
        anchors.rightMargin: prv.sideMargin
        anchors.top: topLayout.bottom
        spacing: 12

        StyledTabBar {
            id: tabBar

            property bool completed: false

            Layout.fillWidth: true
            currentIndex: 0

            onCurrentIndexChanged: {
                if (completed) {
                    scoresPageModel.tabIndex = currentIndex
                }
            }

            NavigationPanel {
                id: navTabPanel
                name: "HomeScoresTabs"
                section: navSec
                direction: NavigationPanel.Horizontal
                order: 2

                accessible.name: qsTrc("project", "Scores tab bar")
                enabled: tabBar.enabled && tabBar.visible

                onNavigationEvent: function (event) {
                    if (event.type === NavigationEvent.AboutActive) {
                        event.setData("controlName", tabBar.currentItem.navigation.name)
                    }
                }
            }
            StyledTabButton {
                navigation.column: 1
                text: qsTrc("project", "New & recent")
                navigation.name: "NewAndRecent"
                navigation.panel: navTabPanel
            }
        }
        NavigationPanel {
            id: viewButtonsNavPanel

            accessible.name: qsTranslate("project", "View buttons")
            direction: NavigationPanel.Horizontal
            enabled: tabBar.enabled && tabBar.visible
            name: "ViewButtons"
            order: 3
            section: navSec
        }

        RadioButtonGroup {
            id: viewTypeRadioButtons

            property int navigationOrderStart: 1

            implicitHeight: ui.theme.defaultButtonSize

            model: [
                { "icon": IconCode.GRID, "title": qsTrc("project", "Grid view"), "value": ScoresPageModel.Grid },
                { "icon": IconCode.LIST, "title": qsTrc("project", "List view"), "value": ScoresPageModel.List }
            ]

            delegate: FlatRadioButton {
                implicitWidth: ui.theme.defaultButtonSize
                implicitHeight: ui.theme.defaultButtonSize

                checked: scoresPageModel.viewType === modelData.value

                iconCode: modelData.icon
                transparent: true
                checkedColor: ui.theme.buttonColor

                navigation.name: "ViewType_" + modelData.title
                navigation.panel: viewButtonsNavPanel
                navigation.order: viewTypeRadioButtons.navigationOrderStart + model.index
                navigation.accessible.name: modelData.title

                onToggled: {
                    scoresPageModel.viewType = modelData.value
                }
            }
        }
    }
    Loader {
        id: contentLoader

        anchors.bottom: buttonsPanel.top
        anchors.topMargin: 24
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: controlsRow.bottom
        sourceComponent: {
            if (!tabBar.completed || tabBar.currentIndex < 0) {
                return null
            }

            return newAndRecentComp;
        }
    }
    Component {
        id: newAndRecentComp

        RecentScoresView {
            anchors.fill: parent
            backgroundColor: background.color
            navigationSection: navSec
            navigationOrder: 4
            viewType: scoresPageModel.viewType
            searchText: searchField.searchText
            sideMargin: prv.sideMargin

            onCreateNewScoreRequested: {
                scoresPageModel.createNewScore()
            }
            onOpenScoreRequested: function (scorePath, displayName) {
                Qt.callLater(scoresPageModel.openScore, scorePath, displayName)
            }
            onRevealInFileBrowserRequested: function (scorePath) {
                Qt.callLater(scoresPageModel.revealInFileBrowser, scorePath)
            }
        }
    }
    Rectangle {
        id: buttonsPanel

        anchors.bottom: parent.bottom
        height: 100
        width: parent.width
        color: ui.theme.backgroundSecondaryColor

        NavigationPanel {
            id: navBottomPanel
            name: "RecentScoresBottom"
            section: navSec
            direction: NavigationPanel.Horizontal
            order: 5

            //: accessibility name for the panel at the bottom of the "Scores" page
            accessible.name: qsTrc("project", "Scores actions")
        }
        Row {
            anchors.right: parent.right
            anchors.rightMargin: prv.sideMargin
            anchors.verticalCenter: parent.verticalCenter
            spacing: 12

            FlatButton {
                navigation.name: "NewScore"
                navigation.panel: navBottomPanel
                navigation.column: 2
                accentButton: true
                text: qsTrc("project", "New")

                onClicked: {
                    scoresPageModel.createNewScore()
                }
            }
            FlatButton {
                navigation.column: 4
                navigation.name: "Open other Score"
                navigation.panel: navBottomPanel
                text: qsTrc("project", "Open other…")

                onClicked: {
                    scoresPageModel.openOther()
                }
            }
        }
    }
}
