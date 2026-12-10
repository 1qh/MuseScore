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
        tabBar.currentIndex = 0;
        tabBar.completed = true;
    }
    onSubSectionChanged: applySubSection()

    QtObject {
        id: prv

        readonly property int sideMargin: 46
    }
    NavigationSection {
        id: navSec

        enabled: root.enabled && root.visible
        name: "RecentScores"
        order: 3

        onActiveChanged: {
            if (navSec.active) {
                root.forceActiveFocus();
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

        anchors.left: parent.left
        anchors.leftMargin: prv.sideMargin
        anchors.right: parent.right
        anchors.rightMargin: prv.sideMargin
        anchors.top: parent.top
        anchors.topMargin: prv.sideMargin
        spacing: 12

        NavigationPanel {
            id: navSearchPanel

            accessible.name: qsTrc("project", "Scores")
            enabled: topLayout.enabled && topLayout.visible
            name: "HomeScoresSearch"
            order: 1
            section: navSec
        }
        StyledTextLabel {
            id: pageTitle

            Layout.fillWidth: true
            font: ui.theme.titleBoldFont
            horizontalAlignment: Text.AlignLeft
            text: qsTrc("project", "Scores")
        }
        SearchField {
            id: searchField

            Layout.preferredWidth: 220
            accessible.name: qsTrc("project", "Search recent scores")
            navigation.name: "Scores Search"
            navigation.order: 1
            navigation.panel: navSearchPanel
        }
    }
    RowLayout {
        id: controlsRow

        anchors.left: parent.left
        anchors.leftMargin: prv.sideMargin
        anchors.right: parent.right
        anchors.rightMargin: prv.sideMargin
        anchors.top: topLayout.bottom
        anchors.topMargin: prv.sideMargin
        spacing: 12

        StyledTabBar {
            id: tabBar

            property bool completed: false

            Layout.fillWidth: true

            onCurrentIndexChanged: {
                if (completed) {
                    scoresPageModel.tabIndex = currentIndex;
                }
            }

            NavigationPanel {
                id: navTabPanel

                accessible.name: qsTrc("project", "Scores tab bar")
                direction: NavigationPanel.Horizontal
                enabled: tabBar.enabled && tabBar.visible
                name: "HomeScoresTabs"
                order: 2
                section: navSec

                onNavigationEvent: function (event) {
                    if (event.type === NavigationEvent.AboutActive) {
                        event.setData("controlName", tabBar.currentItem.navigation.name);
                    }
                }
            }
            StyledTabButton {
                navigation.column: 1
                navigation.name: "NewAndRecent"
                navigation.panel: navTabPanel
                text: qsTrc("project", "New & recent")
            }
        }
        NavigationPanel {
            id: viewButtonsNavPanel

            accessible.name: qsTrc("project", "View buttons")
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
                {
                    "icon": IconCode.GRID,
                    "title": qsTrc("project", "Grid view"),
                    "value": ScoresPageModel.Grid
                },
                {
                    "icon": IconCode.LIST,
                    "title": qsTrc("project", "List view"),
                    "value": ScoresPageModel.List
                }
            ]

            delegate: FlatRadioButton {
                checked: scoresPageModel.viewType === modelData.value
                checkedColor: ui.theme.buttonColor
                iconCode: modelData.icon
                implicitHeight: ui.theme.defaultButtonSize
                implicitWidth: ui.theme.defaultButtonSize
                navigation.accessible.name: modelData.title
                navigation.name: "ViewType_" + modelData.title
                navigation.order: viewTypeRadioButtons.navigationOrderStart + model.index
                navigation.panel: viewButtonsNavPanel
                transparent: true

                onToggled: {
                    scoresPageModel.viewType = modelData.value;
                }
            }
        }
    }
    Loader {
        id: contentLoader

        anchors.bottom: buttonsPanel.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: controlsRow.bottom
        anchors.topMargin: 24
        sourceComponent: {
            if (!tabBar.completed || tabBar.currentIndex < 0) {
                return null;
            }

            return newAndRecentComp;
        }
    }
    Component {
        id: newAndRecentComp

        RecentScoresView {
            anchors.fill: parent
            backgroundColor: background.color
            navigationOrder: 4
            navigationSection: navSec
            searchText: searchField.searchText
            sideMargin: prv.sideMargin
            viewType: scoresPageModel.viewType

            onCreateNewScoreRequested: {
                scoresPageModel.createNewScore();
            }
            onOpenScoreRequested: function (scorePath, displayName) {
                Qt.callLater(scoresPageModel.openScore, scorePath, displayName);
            }
            onRevealInFileBrowserRequested: function (scorePath) {
                Qt.callLater(scoresPageModel.revealInFileBrowser, scorePath);
            }
        }
    }
    Rectangle {
        id: buttonsPanel

        anchors.bottom: parent.bottom
        color: ui.theme.backgroundSecondaryColor
        height: 100
        width: parent.width

        NavigationPanel {
            id: navBottomPanel

            //: accessibility name for the panel at the bottom of the "Scores" page
            accessible.name: qsTrc("project", "Scores actions")
            direction: NavigationPanel.Horizontal
            name: "RecentScoresBottom"
            order: 5
            section: navSec
        }
        Row {
            anchors.right: parent.right
            anchors.rightMargin: prv.sideMargin
            anchors.verticalCenter: parent.verticalCenter
            spacing: 12

            FlatButton {
                accentButton: true
                navigation.column: 2
                navigation.name: "NewScore"
                navigation.panel: navBottomPanel
                text: qsTrc("project", "New")

                onClicked: {
                    scoresPageModel.createNewScore();
                }
            }
            FlatButton {
                navigation.column: 4
                navigation.name: "Open other Score"
                navigation.panel: navBottomPanel
                text: qsTrc("project", "Open other…")

                onClicked: {
                    scoresPageModel.openOther();
                }
            }
        }
    }
}
