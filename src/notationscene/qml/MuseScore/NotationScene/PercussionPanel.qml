/*
* SPDX-License-Identifier: GPL-3.0-only
* MuseScore-Studio-CLA-applies
*
* MuseScore Studio
* Music Composition & Notation
*
* Copyright (C) 2024 MuseScore Limited and others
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
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents
import MuseScore.NotationScene

Item {
    id: root

    property int contentNavigationPanelOrderStart: 1
    property NavigationSection navigationSection: null
    property Component toolbarComponent: PercussionPanelToolBar {
        model: percModel
        navigationOrderStart: root.contentNavigationPanelOrderStart
        navigationSection: root.navigationSection
        panelWidth: root.width
    }

    signal resizeRequested(var newWidth, var newHeight)

    function resizePanelToContentHeight() {
        var newHeight = (Math.min(padGrid.numRows, 2) * padGrid.cellHeight) + (soundTitleLabel.height * 2);
        root.resizeRequested(root.width, newHeight);
    }

    anchors.fill: parent
    implicitHeight: soundTitleLabel.height + Math.max(rowLayout.height, panelDisabledLabel.visible
                                                      ? panelDisabledLabel.implicitHeight : 0)
    implicitWidth: Math.max(rowLayout.implicitWidth, soundTitleLabel.implicitWidth + soundTitleIcon.implicitWidth
                            + soundTitleIcon.anchors.rightMargin + soundTitleLabel.anchors.rightMargin,
                            panelDisabledLabel.visible ? panelDisabledLabel.implicitWidth : 0)

    Component.onCompleted: {
        padGrid.model.init();
        root.resizePanelToContentHeight();
    }

    PercussionPanelModel {
        id: percModel

        Component.onCompleted: {
            percModel.init();
        }
        onCurrentPanelModeChanged: {
            // Cancel any active keyboard swaps when the panel mode changes
            if (padGrid.isKeyboardSwapActive) {
                padGrid.swapOriginPad = null;
                padGrid.isKeyboardSwapActive = false;
                padGrid.model.endPadSwap(-1);
            }
        }
    }
    StyledIconLabel {
        id: soundTitleIcon

        anchors.right: soundTitleLabel.left
        anchors.rightMargin: 6
        anchors.verticalCenter: soundTitleLabel.verticalCenter
        color: ui.theme.fontPrimaryColor
        iconCode: IconCode.AUDIO
        visible: percModel.enabled && !percModel.soundTitle.isEmpty
    }
    StyledTextLabel {
        id: soundTitleLabel

        text: percModel.soundTitle
        visible: percModel.enabled && !percModel.soundTitle.isEmpty

        anchors {
            bottomMargin: 8
            right: root.right
            rightMargin: 16
            top: root.top
        }
    }
    StyledFlickable {
        id: flickable

        function goToBottom() {
            var endY = flickable.contentHeight * (1.0 - flickable.visibleArea.heightRatio);
            flickable.contentY = endY;
        }

        StyledScrollBar.vertical: verticalScrollBar
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: soundTitleLabel.bottom
        contentHeight: rowLayout.height + rowLayout.anchors.topMargin
        contentWidth: rowLayout.width
        width: Math.min(rowLayout.width, parent.width)

        RowLayout {
            id: rowLayout

            // side columns being the "delete row" buttons on the left, and the "add row" button on the right
            readonly property int sideColumnsWidth: addRowButton.width

            anchors.top: parent.top
            anchors.topMargin: Math.max((flickable.height - height) / 2, 0)
            height: padGrid.cellHeight * padGrid.numRows
            spacing: padGrid.spacing / 2

            QtObject {
                id: navigationPrv

                // This variable ensures we stay within a given pad when tabbing back-and-forth between "main" and
                // "footer" controls. It's also used to tab to the associated delete button for a given empty row
                property var currentPadNavigationIndex: [0, 0]

                function onPadNavigationEvent(event) {
                    var navigationRow = navigationPrv.currentPadNavigationIndex[0];
                    var navigationColumn = navigationPrv.currentPadNavigationIndex[1];

                    if (navigationRow >= padGrid.numRows || navigationColumn >= padGrid.numColumns) {
                        navigationPrv.currentPadNavigationIndex = [0, 0];
                    }

                    if (event.type === NavigationEvent.AboutActive) {
                        event.setData("controlIndex", navigationPrv.currentPadNavigationIndex);
                    }
                }
            }
            NavigationPanel {
                id: deleteButtonsPanel

                enabled: deleteButtonsColumn.visible
                name: "PercussionPanelDeleteRowButtons"
                order: padFootersNavPanel.order + 1
                section: root.navigationSection

                onNavigationEvent: function (event) {
                    // Use the last known "pad navigation row" and tab to the associated delete button if it exists
                    var padNavigationRow = navigationPrv.currentPadNavigationIndex[0];
                    if (padGrid.numRows > 1) {
                        event.setData("controlIndex", [padNavigationRow, 0]);
                    }
                }
            }
            Column {
                id: deleteButtonsColumn

                Layout.alignment: Qt.AlignTop
                Layout.fillHeight: true
                enabled: !padGrid.isKeyboardSwapActive
                visible: percModel.currentPanelMode === PanelMode.EDIT_LAYOUT
                width: rowLayout.sideColumnsWidth

                Repeater {
                    id: deleteRepeater

                    model: padGrid.numRows

                    delegate: Item {
                        id: deleteButtonArea

                        required property int index

                        height: padGrid.cellHeight
                        width: parent.width

                        FlatButton {
                            id: deleteButton

                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            backgroundRadius: deleteButton.width / 2
                            icon: IconCode.DELETE_TANK
                            visible: padGrid.numRows > 1

                            onClicked: {
                                padGrid.model.deleteRow(deleteButtonArea.index);
                            }

                            navigation {
                                column: 0
                                panel: deleteButtonsPanel
                                row: deleteButtonArea.index
                            }
                        }
                    }
                }
            }
            GridView {
                id: padGrid

                property bool isKeyboardSwapActive: false
                readonly property int numColumns: model.numColumns
                readonly property int numRows: Math.floor(model.numPads / numColumns)
                readonly property int spacing: 12
                property PercussionPanelPad swapOriginPad: null

                Layout.fillHeight: true
                Layout.preferredWidth: width
                cellHeight: 100 + padGrid.spacing
                cellWidth: 100 + padGrid.spacing
                interactive: false
                model: percModel.padListModel
                width: cellWidth * numColumns

                delegate: Item {
                    id: padArea

                    required property int index
                    required property PercussionPanelPadModel padModel

                    height: padGrid.cellHeight
                    width: padGrid.cellWidth

                    states: [
                        // If this is the swap target - move the swappable area to the swap origin (preview the swap)
                        State {
                            name: "SWAP_TARGET"
                            when: Boolean(padGrid.swapOriginPad) && (pad.containsDrag || pad.padNavigation.active)
                                  && padGrid.swapOriginPad !== pad

                            ParentChange {
                                parent: padGrid.swapOriginPad
                                target: pad.swappableArea
                            }
                            AnchorChanges {
                                anchors.horizontalCenter: padGrid.swapOriginPad.horizontalCenter
                                anchors.verticalCenter: padGrid.swapOriginPad.verticalCenter
                                target: pad.swappableArea
                            }
                            PropertyChanges {
                                showEditOutline: true
                                target: pad
                            }

                            // Origin background not needed for the dragged pad when a preview is taking place...
                            PropertyChanges {
                                showOriginBackground: false
                                target: padGrid.swapOriginPad
                            }

                            // In the case of a keyboard swap, we also need to move the origin pad
                            ParentChange {
                                parent: pad
                                target: padGrid.isKeyboardSwapActive && Boolean(padGrid.swapOriginPad)
                                        ? padGrid.swapOriginPad.swappableArea : null
                            }
                            AnchorChanges {
                                anchors.horizontalCenter: pad.horizontalCenter
                                anchors.verticalCenter: pad.verticalCenter
                                target: padGrid.isKeyboardSwapActive && Boolean(padGrid.swapOriginPad)
                                        ? padGrid.swapOriginPad.swappableArea : null
                            }
                        }
                    ]

                    PercussionPanelPad {
                        id: pad

                        anchors.centerIn: parent
                        dragParent: root
                        footerNavigation.panel: padFootersNavPanel
                        height: parent.height + pad.totalBorderWidth - padGrid.spacing
                        navigationColumn: padArea.index % padGrid.numColumns
                        navigationRow: padArea.index / padGrid.numColumns
                        notationPreviewBackgroundColor: percModel.notationPreviewBackgroundColor
                        notationPreviewNumStaffLines: percModel.notationPreviewNumStaffLines
                        padModel: padArea.padModel
                        padNavigation.panel: padsNavPanel
                        panelEnabled: percModel.enabled
                        panelHasActiveKeyboardSwap: padGrid.isKeyboardSwapActive
                        panelMode: percModel.currentPanelMode

                        // When swapping, only show the outline for the swap origin  and the swap target...
                        showEditOutline: percModel.currentPanelMode === PanelMode.EDIT_LAYOUT && (!Boolean(
                                                                                                      padGrid.swapOriginPad)
                                                                                                  || padGrid.swapOriginPad
                                                                                                  === pad)
                        showOriginBackground: pad.containsDrag || (pad === padGrid.swapOriginPad &&
                                                                   !padGrid.isKeyboardSwapActive)
                        useNotationPreview: percModel.useNotationPreview
                        width: parent.width + pad.totalBorderWidth - padGrid.spacing

                        onCancelPadSwapRequested: {
                            padGrid.swapOriginPad = null;
                            padGrid.isKeyboardSwapActive = false;
                            padGrid.model.endPadSwap(-1);
                        }
                        onEndPadSwapRequested: {
                            padGrid.swapOriginPad = null;
                            padGrid.isKeyboardSwapActive = false;
                            padGrid.model.endPadSwap(padArea.index);
                        }
                        onHasActiveControlChanged: {
                            if (!pad.hasActiveControl) {
                                return;
                            }
                            navigationPrv.currentPadNavigationIndex = [pad.navigationRow, pad.navigationColumn];
                        }
                        onStartPadSwapRequested: function (isKeyboardSwap) {
                            padGrid.swapOriginPad = pad;
                            padGrid.isKeyboardSwapActive = isKeyboardSwap;
                            padGrid.model.startPadSwap(padArea.index);
                            if (isKeyboardSwap) {
                                pad.padNavigation.requestActive();
                            }
                        }

                        Connections {
                            function onNumPadsChanged() {
                                root.resizePanelToContentHeight();
                            }
                            function onPadFocusRequested(padIndex) {
                                if (padArea.index !== padIndex) {
                                    return;
                                }

                                // Focus pad only if keyboard navigation has started
                                if (root.navigationSection.active) {
                                    pad.padNavigation.requestActive();
                                }
                            }

                            target: padGrid.model
                        }
                    }
                }

                NavigationPanel {
                    id: padsNavPanel

                    name: "PercussionPanelPads"
                    order: root.contentNavigationPanelOrderStart + 2 // +2 for toolbar

                    section: root.navigationSection

                    onNavigationEvent: function (event) {
                        navigationPrv.onPadNavigationEvent(event);
                    }
                }
                NavigationPanel {
                    id: padFootersNavPanel

                    enabled: percModel.currentPanelMode !== PanelMode.EDIT_LAYOUT
                    name: "PercussionPanelFooters"
                    order: padsNavPanel.order + 1
                    section: root.navigationSection

                    onNavigationEvent: function (event) {
                        navigationPrv.onPadNavigationEvent(event);
                    }
                }
            }
            NavigationPanel {
                id: addRowButtonPanel

                enabled: addRowButton.visible
                name: "PercussionPanelAddRowButton"
                order: deleteButtonsPanel.order + 1
                section: root.navigationSection
            }
            FlatButton {
                id: addRowButton

                // Display to the right of the last pad
                Layout.alignment: Qt.AlignBottom
                Layout.bottomMargin: (padGrid.cellHeight / 2) - (height / 2)
                drawFocusBorderInsideRect: true
                enabled: !padGrid.isKeyboardSwapActive
                icon: IconCode.PLUS
                navigation.panel: addRowButtonPanel
                orientation: Qt.Horizontal
                text: qsTrc("notation/percussion", "Add row")
                visible: percModel.currentPanelMode === PanelMode.EDIT_LAYOUT

                onClicked: {
                    padGrid.model.addEmptyRow(/*focusFirstInNewRow*/ true);
                    flickable.goToBottom();
                }
            }
        }
        StyledTextLabel {
            id: panelDisabledLabel

            anchors.centerIn: parent
            anchors.verticalCenterOffset: rowLayout.anchors.topMargin / 2
            font: ui.theme.bodyFont
            text: qsTrc("notation/percussion", "Select an unpitched percussion staff to see available sounds")
            visible: !percModel.enabled
        }
    }
    StyledScrollBar {
        id: verticalScrollBar

        anchors.right: root.right
        height: root.height
    }
}
