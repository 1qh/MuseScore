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
import MuseScore.Playback

import "internal"

ColumnLayout {
    id: root

    property int contentNavigationPanelOrderStart: 1
    property alias contextMenuModel: contextMenuModel
    property NavigationSection navigationSection: null
    property Component toolbarComponent: MixerPanelToolbar {
        navigation.order: root.contentNavigationPanelOrderStart
        navigation.section: root.navigationSection
    }

    signal resizeRequested(var newWidth, var newHeight)

    function resizePanelToContent() {
        if (contentColumn.completed && implicitHeight > 0) {
            root.resizeRequested(implicitWidth, implicitHeight);
        }
    }
    function scrollToFocusedItem(focusedIndex) {
        let targetScrollPosition = (focusedIndex) * (prv.channelItemWidth + 1); // + 1 for separators
        let maxContentX = flickable.contentWidth - flickable.width;

        if (targetScrollPosition + prv.channelItemWidth > flickable.contentX + flickable.width) {
            flickable.contentX = Math.min(targetScrollPosition + prv.channelItemWidth - flickable.width, maxContentX);
        } else if (targetScrollPosition < flickable.contentX) {
            flickable.contentX = Math.max(targetScrollPosition - prv.channelItemWidth, 0);
        }
    }

    implicitHeight: contentColumn.height + (horizontalScrollBar.isScrollbarNeeded ? scrollBarRow.height : 0)
    implicitWidth: flickable.contentWidth + (verticalScrollBar.isScrollbarNeeded ? verticalScrollBar.implicitWidth : 0)
    spacing: 0

    onHeightChanged: {
        flickable.positionViewAtEnd();
    }
    onImplicitHeightChanged: {
        Qt.callLater(root.resizePanelToContent);
    }
    onImplicitWidthChanged: Qt.callLater(root.resizePanelToContent)

    QtObject {
        id: prv

        readonly property real channelItemWidth: 108
        property var currentNavigateControlIndex: undefined
        readonly property real headerWidth: 98
        property bool isPanelActivated: false

        function setNavigateControlIndex(index) {
            if (!Boolean(prv.currentNavigateControlIndex) || index.row !== prv.currentNavigateControlIndex.row
                    || index.column !== prv.currentNavigateControlIndex.column) {
                prv.isPanelActivated = false;
            }

            prv.currentNavigateControlIndex = index;
        }
    }
    MixerPanelModel {
        id: mixerPanelModel

        function setupConnections() {
            for (let i = 0; i < mixerPanelModel.rowCount(); i++) {
                let item = mixerPanelModel.get(i);
                item.channelItem.panel.navigationEvent.connect(function (event) {
                    if (event.type === NavigationEvent.AboutActive) {
                        if (Boolean(prv.currentNavigateControlIndex)) {
                            event.setData("controlIndex", [prv.currentNavigateControlIndex.row,
                                                           prv.currentNavigateControlIndex.column]);
                            event.setData("controlOptional", true);
                        }

                        prv.isPanelActivated = true;
                        scrollToFocusedItem(i);
                    }
                });
            }
        }

        navigationOrderStart: root.contentNavigationPanelOrderStart + 1 // +1 for toolbar

        navigationSection: root.navigationSection

        onModelReset: {
            Qt.callLater(setupConnections);
        }
    }
    MixerPanelContextMenuModel {
        id: contextMenuModel

        Component.onCompleted: {
            contextMenuModel.load();
        }
    }
    StyledFlickable {
        id: flickable

        property bool completed: false
        property bool resourcePickingActive: soundSection.resourcePickingActive

        function positionViewAtEnd() {
            if (!flickable.completed) {
                return;
            }

            if (flickable.contentY == flickable.contentHeight) {
                return;
            }

            flickable.contentY = flickable.contentHeight - flickable.height;
        }

        Layout.fillHeight: true
        Layout.fillWidth: true
        ScrollBar.horizontal: horizontalScrollBar
        contentHeight: Math.max(contentColumn.height, height)
        contentWidth: (contextMenuModel.labelsSectionVisible ? prv.headerWidth + 1 : 0) + mixerPanelModel.count * (prv.channelItemWidth
                                                                                                                   + 1)
        implicitHeight: contentColumn.height
        implicitWidth: contentWidth
        interactive: (height < contentHeight || width < contentWidth) && !flickable.resourcePickingActive

        ScrollBar.vertical: StyledScrollBar {
            id: verticalScrollBar

            policy: ScrollBar.AlwaysOn
        }

        Component.onCompleted: {
            flickable.completed = true;
        }
        onContentHeightChanged: {
            flickable.positionViewAtEnd();
        }

        Row {
            id: separators

            anchors.fill: parent
            anchors.leftMargin: contextMenuModel.labelsSectionVisible ? prv.headerWidth : prv.channelItemWidth
            spacing: prv.channelItemWidth

            Repeater {
                model: contextMenuModel.labelsSectionVisible ? mixerPanelModel.count + 1 : mixerPanelModel.count

                SeparatorLine {
                    orientation: Qt.Vertical
                }
            }
        }
        Column {
            id: contentColumn

            property bool completed: false

            anchors.bottom: parent.bottom
            spacing: 0
            width: flickable.contentWidth

            Component.onCompleted: {
                contentColumn.completed = true;
                Qt.callLater(root.resizePanelToContent);
            }

            MixerSoundSection {
                id: soundSection

                channelItemWidth: prv.channelItemWidth
                headerVisible: contextMenuModel.labelsSectionVisible
                headerWidth: prv.headerWidth
                model: mixerPanelModel
                navigationRowStart: 1
                needReadChannelName: prv.isPanelActivated
                spacingAbove: 8
                visible: contextMenuModel.soundSectionVisible

                onNavigateControlIndexChanged: function (index) {
                    prv.setNavigateControlIndex(index);
                }
            }
            MixerFaderSection {
                id: faderSection

                channelItemWidth: prv.channelItemWidth
                headerVisible: contextMenuModel.labelsSectionVisible
                headerWidth: prv.headerWidth
                model: mixerPanelModel
                navigationRowStart: 500
                needReadChannelName: prv.isPanelActivated
                spacingAbove: -3
                spacingBelow: -2
                visible: contextMenuModel.faderSectionVisible

                onNavigateControlIndexChanged: function (index) {
                    prv.setNavigateControlIndex(index);
                }
            }
            MixerMuteAndSoloSection {
                id: muteAndSoloSection

                channelItemWidth: prv.channelItemWidth
                headerVisible: contextMenuModel.labelsSectionVisible
                headerWidth: prv.headerWidth
                model: mixerPanelModel
                navigationRowStart: 600
                needReadChannelName: prv.isPanelActivated
                visible: contextMenuModel.muteAndSoloSectionVisible

                onNavigateControlIndexChanged: function (index) {
                    prv.setNavigateControlIndex(index);
                }
            }
            MixerTitleSection {
                id: titleSection

                channelItemWidth: prv.channelItemWidth
                headerVisible: contextMenuModel.labelsSectionVisible
                headerWidth: prv.headerWidth
                model: mixerPanelModel
                navigationRowStart: 700
                needReadChannelName: prv.isPanelActivated
                spacingAbove: 2
                spacingBelow: 0
                visible: contextMenuModel.titleSectionVisible

                onNavigateControlIndexChanged: function (index) {
                    prv.setNavigateControlIndex(index);
                }
            }
        }
    }
    Column {
        id: scrollBarRow

        Layout.fillWidth: true
        spacing: 0
        visible: horizontalScrollBar.isScrollbarNeeded

        SeparatorLine {
        }
        StyledScrollBar {
            id: horizontalScrollBar

            policy: ScrollBar.AlwaysOn
            width: parent.width
        }
    }
}
