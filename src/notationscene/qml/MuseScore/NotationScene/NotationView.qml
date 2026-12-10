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
import QtQuick.Layouts
import QtQuick.Controls

import Muse.Ui
import Muse.UiComponents
import MuseScore.NotationScene
import MuseScore.Playback

import "internal"

FocusScope {
    id: root

    property alias defaultNavigationControl: fakeNavCtrl
    property bool isBraillePanelVisible: false
    property alias isMainView: notationView.isMainView
    property alias isNavigatorVisible: notationNavigator.visible
    property alias name: notationView.objectName
    readonly property alias navigationOrderEnd: searchPopup.navigationOrderEnd
    readonly property alias navigationSection: navSec
    property alias paintView: notationView
    property alias publishMode: notationView.publishMode
    property alias readOnly: notationView.readOnly

    Component.onCompleted: {
        notationView.load();
    }

    NavigationSection {
        id: navSec

        enabled: root.visible
        name: "NotationView"
        order: 5
    }
    QtObject {
        id: prv

        readonly property int scrollbarMargin: 4
    }
    NotationContextMenuModel {
        id: contextMenuModel
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        NotationSwitchPanel {
            id: tabPanel

            Layout.fillWidth: true
            navigationPanel.order: 1
            navigationPanel.section: navSec

            // The score fills the window: open scores are switched from the Window menu
            visible: false
        }
        SeparatorLine {
            visible: tabPanel.visible
        }
        SplitView {
            id: splitView

            Layout.fillHeight: true
            Layout.fillWidth: true
            orientation: notationNavigator.orientation === Qt.Horizontal ? Qt.Vertical : Qt.Horizontal

            handle: Rectangle {
                id: resizingHandle

                color: ui.theme.strokeColor
                implicitHeight: 4
                implicitWidth: 4

                states: [
                    State {
                        name: "PRESSED"
                        when: resizingHandle.SplitHandle.pressed

                        PropertyChanges {
                            opacity: ui.theme.accentOpacityHit
                            target: resizingHandle
                        }
                    },
                    State {
                        name: "HOVERED"
                        when: resizingHandle.SplitHandle.hovered

                        PropertyChanges {
                            opacity: ui.theme.accentOpacityHover
                            target: resizingHandle
                        }
                    }
                ]
            }

            StyledViewScrollAndZoomArea {
                SplitView.fillHeight: true
                SplitView.fillWidth: true
                horizontalScrollbarSize: notationView.horizontalScrollbarSize
                startHorizontalScrollPosition: notationView.startHorizontalScrollPosition
                startVerticalScrollPosition: notationView.startVerticalScrollPosition
                verticalScrollbarSize: notationView.verticalScrollbarSize

                onPinchToZoom: function (scale, pos) {
                    notationView.pinchToZoom(scale, pos);
                }
                onScrollHorizontal: function (newPos) {
                    notationView.scrollHorizontal(newPos);
                }
                onScrollVertical: function (newPos) {
                    notationView.scrollVertical(newPos);
                }

                NotationPaintView {
                    id: notationView

                    property NavigationPanel navigationPanel: NavigationPanel {
                        direction: NavigationPanel.Both
                        enabled: notationView.enabled && notationView.visible
                        name: "ScoreView"
                        order: tabPanel.navigationPanel.order + 1
                        section: navSec
                    }

                    anchors.fill: parent

                    onActiveFocusRequested: {
                        fakeNavCtrl.requestActive();
                    }
                    onHideContextMenuRequested: {
                        contextMenuLoader.close();
                    }
                    onHideElementPopupRequested: {
                        popUpLoader.updateShow(AbstractElementPopupModel.TYPE_UNDEFINED);
                    }
                    onShowContextMenuRequested: function (elementType, viewPos) {
                        contextMenuModel.loadItems(elementType);
                        contextMenuLoader.show(viewPos, contextMenuModel.items);
                    }
                    onShowElementPopupRequested: function (popupType) {
                        popUpLoader.updateShow(popupType);
                    }
                    onViewportChanged: {
                        notationNavigator.setCursorRect(viewport);
                    }

                    NavigationControl {
                        id: fakeNavCtrl

                        enabled: notationView.enabled && notationView.visible
                        name: "Score"
                        order: 1
                        panel: notationView.navigationPanel

                        onActiveChanged: {
                            if (fakeNavCtrl.active) {
                                notationView.forceFocusIn();

                                if (notationView.navigationPanel.highlight) {
                                    notationView.selectOnNavigationActive();
                                }
                            } else {
                                notationView.focus = false;
                            }
                        }
                    }
                    NavigationFocusBorder {
                        drawOutsideParent: false
                        navigationCtrl: fakeNavCtrl
                    }
                    Rectangle {
                        id: playbackCursor

                        Component.onCompleted: {
                            notationView.setPlaybackCursorItem(playbackCursor);
                        }
                    }
                    ContextMenuLoader {
                        id: contextMenuLoader

                        onClosed: notationView.onContextMenuIsOpenChanged(false)
                        onHandleMenuItem: function (itemId) {
                            contextMenuModel.handleMenuItem(itemId);
                        }
                        onOpened: notationView.onContextMenuIsOpenChanged(true)
                    }
                    ElementPopupLoader {
                        id: popUpLoader

                        property int popupType: AbstractElementPopupModel.TYPE_UNDEFINED
                        property bool updateShowScheduled: false

                        function doUpdateShow() {
                            updateShowScheduled = false;

                            if (popupType !== AbstractElementPopupModel.TYPE_UNDEFINED) {
                                show(popupType);
                            } else {
                                close();
                            }
                        }
                        function updateShow(popupType) {
                            this.popupType = popupType;
                            if (!updateShowScheduled) {
                                Qt.callLater(doUpdateShow);
                                updateShowScheduled = true;
                            }
                        }

                        navigationOrderStart: notationView.navigationPanel.order + 1
                        notationViewNavigationSection: navSec

                        onClosed: {
                            notationView.onElementPopupIsOpenChanged(AbstractElementPopupModel.TYPE_UNDEFINED);
                        }
                        onOpened: function (popupType) {
                            notationView.onElementPopupIsOpenChanged(popupType);
                        }
                    }
                }
            }
            Loader {
                id: notationNavigator

                readonly property NotationNavigator navigatorItem: item as NotationNavigator
                property var orientation: navigatorItem?.orientation ?? Qt.Horizontal

                function setCursorRect(viewport) {
                    if (navigatorItem) {
                        navigatorItem.setCursorRect(viewport);
                    }
                }

                SplitView.minimumHeight: 30
                SplitView.minimumWidth: 30
                SplitView.preferredHeight: 100
                SplitView.preferredWidth: 100
                sourceComponent: visible ? navigatorComp : null
                visible: false
            }
            Component {
                id: navigatorComp

                NotationNavigator {
                    property bool isVertical: orientation === Qt.Vertical

                    objectName: root.name + "Navigator"

                    Component.onCompleted: {
                        load();
                    }
                    onMoveNotationRequested: function (dx, dy) {
                        notationView.moveCanvas(dx, dy);
                    }
                }
            }
        }
        SearchPopup {
            id: searchPopup

            Layout.fillWidth: true
            navigationOrderStart: popUpLoader.navigationOrderEnd + 1
            navigationPanel.section: navSec

            onClosed: {
                fakeNavCtrl.requestActive();
            }
        }
    }
}
