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

    property alias name: notationView.objectName
    property alias publishMode: notationView.publishMode
    property alias readOnly: notationView.readOnly

    property alias paintView: notationView

    property alias isNavigatorVisible: notationNavigator.visible
    property alias isBraillePanelVisible: brailleViewLoader.active
    property alias isMainView: notationView.isMainView

    property alias defaultNavigationControl: fakeNavCtrl

    readonly property alias navigationSection: navSec
    readonly property alias navigationOrderEnd: searchPopup.navigationOrderEnd

    NavigationSection {
        id: navSec
        name: "NotationView"
        order: 5
        enabled: root.visible
    }

    QtObject {
        id: prv
        readonly property int scrollbarMargin: 4
    }

    NotationContextMenuModel {
        id: contextMenuModel
    }

    Component.onCompleted: {
        notationView.load()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        NotationSwitchPanel {
            id: tabPanel
            Layout.fillWidth: true

            navigationPanel.section: navSec
            navigationPanel.order: 1

            // The score fills the window: open scores are switched from the Window menu
            visible: false
        }
        SeparatorLine {
            visible: tabPanel.visible
        }
        SplitView {
            id: splitView

            Layout.fillWidth: true
            Layout.fillHeight: true

            orientation: notationNavigator.orientation === Qt.Horizontal ? Qt.Vertical : Qt.Horizontal

            StyledViewScrollAndZoomArea {
                SplitView.fillWidth: true
                SplitView.fillHeight: true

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
                        name: "ScoreView"
                        section: navSec
                        enabled: notationView.enabled && notationView.visible
                        direction: NavigationPanel.Both
                        order: tabPanel.navigationPanel.order + 1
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
                        name: "Score"

                        enabled: notationView.enabled && notationView.visible
                        panel: notationView.navigationPanel
                        order: 1

                        onActiveChanged: {
                            if (fakeNavCtrl.active) {
                                notationView.forceFocusIn()

                                if (notationView.navigationPanel.highlight) {
                                    notationView.selectOnNavigationActive()
                                }
                            } else {
                                notationView.focus = false
                            }
                        }
                    }
                    NavigationFocusBorder {
                        navigationCtrl: fakeNavCtrl
                        drawOutsideParent: false
                    }
                    Rectangle {
                        id: playbackCursor

                        Component.onCompleted: {
                            notationView.setPlaybackCursorItem(playbackCursor)
                        }
                    }
                    ContextMenuLoader {
                        id: contextMenuLoader

                        onClosed: notationView.onContextMenuIsOpenChanged(false)
                        onHandleMenuItem: function (itemId) {
                            contextMenuModel.handleMenuItem(itemId)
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
                            notationView.onElementPopupIsOpenChanged(AbstractElementPopupModel.TYPE_UNDEFINED)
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
                sourceComponent: visible ? navigatorComp : null

                function setCursorRect(viewport) {
                    if (navigatorItem) {
                        navigatorItem.setCursorRect(viewport)
                    }
                }
                visible: false
                SplitView.preferredHeight: 100
                SplitView.preferredWidth: 100
                SplitView.minimumWidth: 30

                SplitView.minimumHeight: 30
            }
            Component {
                id: navigatorComp

                NotationNavigator {
                    property bool isVertical: orientation === Qt.Vertical

                    objectName: root.name + "Navigator"

                    Component.onCompleted: {
                        load()
                    }
                    onMoveNotationRequested: function (dx, dy) {
                        notationView.moveCanvas(dx, dy)
                    }
                }
            }

            handle: Rectangle {
                id: resizingHandle

                implicitWidth: 4
                implicitHeight: 4

                color: ui.theme.strokeColor

                states: [
                    State {
                        name: "PRESSED"
                        when: resizingHandle.SplitHandle.pressed
                        PropertyChanges {
                            target: resizingHandle
                            opacity: ui.theme.accentOpacityHit
                        }
                    },
                    State {
                        name: "HOVERED"
                        when: resizingHandle.SplitHandle.hovered
                        PropertyChanges {
                            target: resizingHandle
                            opacity: ui.theme.accentOpacityHover
                        }
                    }
                ]
            }
        }
        SearchPopup {
            id: searchPopup

            Layout.fillWidth: true
            navigationOrderStart: popUpLoader.navigationOrderEnd + 1
            navigationPanel.section: navSec

            onClosed: {
                fakeNavCtrl.requestActive()
            }
        }
    }
    QtObject {
        id: brailleViewLoader

        property bool active: false
    }
}
