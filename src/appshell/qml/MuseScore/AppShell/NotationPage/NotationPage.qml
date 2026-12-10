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

import Muse.Ui
import Muse.UiComponents
import Muse.Dock
import Muse.Extensions
import MuseScore.AppShell

import MuseScore.NotationScene
import MuseScore.Palette
import MuseScore.Inspector
import MuseScore.InstrumentsScene
import MuseScore.Playback

DockPage {
    id: root

    readonly property var horizontalPanelDropDestinations: [root.panelTopDropDestination, root.panelBottomDropDestination]
    readonly property int horizontalPanelMaxHeight: 520
    readonly property int horizontalPanelMinHeight: 100
    readonly property string horizontalPanelsGroup: "HORIZONTAL_PANELS"
    property NavigationSection keynavBottomPanelSec: NavigationSection {
        name: "NavigationBottomPanel"
        enabled: root.visible
        order: 7
    }
    property NavigationSection keynavLeftPanelSec: NavigationSection {
        name: "NavigationLeftPanel"
        enabled: root.visible
        order: 4
    }
    property NavigationSection keynavRightPanelSec: NavigationSection {
        name: "NavigationRightPanel"
        enabled: root.visible
        order: 6
    }
    property NavigationSection keynavTopPanelSec: NavigationSection {
        name: "NavigationTopPanel"
        enabled: root.visible
        order: 3
    }
    property NotationPaintView notationView: null
    property NavigationSection noteInputKeyNavSec: NavigationSection {
        name: "NoteInputSection"
        order: 2
    }
    property NotationPageModel pageModel: NotationPageModel {
        id: notationPageModel
    }
    readonly property int panelMaxDimension: 7500 //! NOTE: Value found experimentally - see issue #27770

    readonly property int panelMinDimension: 10
    required property NavigationSection topToolbarKeyNavSec
    readonly property int verticalPanelDefaultWidth: 300
    readonly property var verticalPanelDropDestinations: [
        {
            "dock": root.centralDock,
            "dropLocation": Location.Left,
            "dropDistance": root.verticalPanelDefaultWidth
        },
        {
            "dock": root.centralDock,
            "dropLocation": Location.Right,
            "dropDistance": root.verticalPanelDefaultWidth
        }
    ]
    readonly property string verticalPanelsGroup: "VERTICAL_PANELS"

    signal moveCanvasRequested(real dx, real dy)

    function navigationPanelSec(location: int): NavigationSection {
        switch (location) {
        case Location.Top:
            return keynavTopPanelSec;
        case Location.Left:
            return keynavLeftPanelSec;
        case Location.Right:
            return keynavRightPanelSec;
        case Location.Bottom:
            return keynavBottomPanelSec;
        }

        return null;
    }

    objectName: "Notation"
    uri: "musescore://notation"

    central: NotationView {
        id: notationView

        isBraillePanelVisible: root.pageModel.liteIsBraillePanelVisible
        name: "MainNotationView"
        isNavigatorVisible: false
        isMainView: true

        Component.onCompleted: {
            root.notationView = notationView.paintView;

            root.setDefaultNavigationControl(notationView.defaultNavigationControl);
        }

        Connections {
            function onMoveCanvasRequested(dx: real, dy: real): void {
                notationView.paintView.canvasMoveRequest = Qt.point(dx, dy);
            }

            target: root
        }
        Component.onDestruction: {
            root.setDefaultNavigationControl(null);
        }
    }
    mainToolBars: [
        DockToolBar {
            id: notationToolBar

            alignment: DockToolBarAlignment.Center
            closable: true
            contentBottomPadding: 2
            defaultFloating: true
            floatable: true
            navigationSection: root.topToolbarKeyNavSec
            objectName: "notationToolBar"
            resizable: false
            separatorsVisible: false
            title: qsTranslate("appshell", "Notation toolbar")

            // Hidden on open: the score view starts as the sheet alone
            visible: false

            NotationToolBar {
                navigationPanel.section: notationToolBar.navigationSection
                navigationPanel.order: 2
            }
        },
        DockToolBar {
            id: playbackToolBar
            separatorsVisible: false

            alignment: DockToolBarAlignment.Right
            resizable: !floating
            contentBottomPadding: floating ? 8 : 2
            contentTopPadding: floating ? 8 : 0
            defaultFloating: true
            dropDestinations: [
                {
                    "dock": notationToolBar,
                    "dropLocation": Location.Right
                }
            ]
            floatable: true
            navigationSection: root.topToolbarKeyNavSec
            objectName: root.pageModel.playbackToolBarId
            title: qsTranslate("appshell", "Playback controls")

            // Hidden on open: the score view starts as the sheet alone
            visible: false

            PlaybackToolBar {
                navigationPanelSection: playbackToolBar.navigationSection
                navigationPanelOrder: 3
                floating: playbackToolBar.floating
            }
        },
        DockToolBar {
            id: extDockToolBar
            separatorsVisible: false
            orientation: Qt.Horizontal

            alignment: DockToolBarAlignment.Right
            contentBottomPadding: floating ? 8 : 2
            contentTopPadding: floating ? 8 : 0
            defaultFloating: true
            dropDestinations: [
                {
                    "dock": notationToolBar,
                    "dropLocation": Location.Right
                },
                {
                    "dock": playbackToolBar,
                    "dropLocation": Location.Right
                }
            ]
            floatable: true
            navigationSection: root.topToolbarKeyNavSec
            objectName: root.pageModel.extensionsToolBarId
            resizable: !floating
            title: qsTranslate("appshell", "Extensions toolbar")

            // Hidden on open: the score view starts as the sheet alone
            visible: false

            ExtensionsToolBar {
                id: extToolBar
                navigationPanel.section: extDockToolBar.navigationSection

                navigationPanel.order: 4
            }
        },
        DockToolBar {
            id: undoRedoToolBar

            alignment: DockToolBarAlignment.Right
            closable: true
            contentBottomPadding: 2
            defaultFloating: true
            floatable: true
            navigationSection: root.topToolbarKeyNavSec
            objectName: root.pageModel.undoRedoToolBarName()
            resizable: false
            separatorsVisible: false
            title: qsTranslate("appshell", "Undo/redo")

            // Hidden on open: the score view starts as the sheet alone
            visible: false

            UndoRedoToolBar {
                navigationPanel.section: undoRedoToolBar.navigationSection
                navigationPanel.order: 5
            }
        }
    ]
    panels: [
        DockPanel {
            id: palettesPanel

            defaultFloating: true
            fitFloatingContent: true
            floatable: true
            minimumHeight: root.panelMinDimension
            maximumHeight: Math.max(root.panelMaxDimension, naturalContentSize.height)
            maximumWidth: floating ? Math.max(root.panelMaxDimension, naturalContentSize.width) :
                                     root.verticalPanelDefaultWidth
            minimumWidth: floating ? root.panelMinDimension : root.verticalPanelDefaultWidth
            objectName: root.pageModel.palettesPanelName()
            title: qsTrc("appshell", "Palettes")

            // Hidden on open: the score view starts as the sheet alone
            visible: false
            navigationSection: root.navigationPanelSec(palettesPanel.location)
            width: root.verticalPanelDefaultWidth
            groupName: root.verticalPanelsGroup
            dropDestinations: root.verticalPanelDropDestinations

            PalettesPanel {
                navigationSection: palettesPanel.navigationSection
                navigationOrderStart: palettesPanel.contentNavigationPanelOrderStart

                Component.onCompleted: {
                    palettesPanel.contextMenuModel = contextMenuModel
                }
            }
        },
        DockPanel {
            id: layoutPanel

            defaultFloating: true
            fitFloatingContent: true
            floatable: true
            minimumHeight: root.panelMinDimension
            maximumHeight: Math.max(root.panelMaxDimension, naturalContentSize.height)
            maximumWidth: floating ? Math.max(root.panelMaxDimension, naturalContentSize.width) :
                                     root.verticalPanelDefaultWidth
            minimumWidth: floating ? root.panelMinDimension : root.verticalPanelDefaultWidth
            objectName: root.pageModel.layoutPanelName()
            title: qsTrc("appshell", "Layout")

            // Hidden on open: the score view starts as the sheet alone
            visible: false
            navigationSection: root.navigationPanelSec(layoutPanel.location)
            width: root.verticalPanelDefaultWidth
            groupName: root.verticalPanelsGroup
            dropDestinations: root.verticalPanelDropDestinations

            LayoutPanel {
                navigationSection: layoutPanel.navigationSection
                navigationOrderStart: layoutPanel.contentNavigationPanelOrderStart

                Component.onCompleted: {
                    layoutPanel.contextMenuModel = menuModel;
                }
            }
        },
        DockPanel {
            id: inspectorPanel

            defaultFloating: true
            floatable: true
            minimumWidth: root.verticalPanelDefaultWidth
            maximumWidth: floating ? root.panelMaxDimension : root.verticalPanelDefaultWidth
            objectName: root.pageModel.inspectorPanelName()
            title: qsTrc("appshell", "Properties")

            // Hidden on open: the score view starts as the sheet alone
            visible: false
            navigationSection: root.navigationPanelSec(inspectorPanel.location)
            width: root.verticalPanelDefaultWidth
            minimumHeight: root.panelMinDimension
            maximumHeight: root.panelMaxDimension
            groupName: root.verticalPanelsGroup
            dropDestinations: root.verticalPanelDropDestinations

            InspectorForm {
                navigationSection: inspectorPanel.navigationSection
                navigationOrderStart: inspectorPanel.contentNavigationPanelOrderStart
                notationView: root.notationView
            }
        },
        DockPanel {
            id: selectionFilterPanel

            defaultFloating: true
            fitFloatingContent: true
            floatable: true
            minimumHeight: root.panelMinDimension
            maximumHeight: Math.max(root.panelMaxDimension, naturalContentSize.height)
            maximumWidth: floating ? Math.max(root.panelMaxDimension, naturalContentSize.width) :
                                     root.verticalPanelDefaultWidth
            navigationSection: root.navigationPanelSec(selectionFilterPanel.location)
            width: root.verticalPanelDefaultWidth
            minimumWidth: floating ? root.panelMinDimension : root.verticalPanelDefaultWidth
            objectName: root.pageModel.selectionFiltersPanelId
            title: qsTranslate("appshell", "Selection filter")
            groupName: root.verticalPanelsGroup

            //! NOTE: hidden by default
            visible: false
            dropDestinations: root.verticalPanelDropDestinations

            SelectionFilterPanel {
                navigationSection: selectionFilterPanel.navigationSection
                navigationOrderStart: selectionFilterPanel.contentNavigationPanelOrderStart
            }
        },
        DockPanel {
            id: undoHistoryPanel

            defaultFloating: true
            fitFloatingContent: true
            floatable: true
            groupName: root.verticalPanelsGroup
            location: Location.Right
            minimumHeight: root.panelMinDimension
            maximumHeight: Math.max(root.panelMaxDimension, naturalContentSize.height)
            maximumWidth: floating ? Math.max(root.panelMaxDimension, naturalContentSize.width) :
                                     root.verticalPanelDefaultWidth
            navigationSection: root.navigationPanelSec(undoHistoryPanel.location)
            width: root.verticalPanelDefaultWidth
            minimumWidth: floating ? root.panelMinDimension : root.verticalPanelDefaultWidth
            objectName: root.pageModel.undoHistoryPanelId
            title: qsTranslate("notation", "History")

            //! NOTE: hidden by default
            visible: false
            dropDestinations: root.verticalPanelDropDestinations

            UndoHistoryPanel {
                navigationSection: undoHistoryPanel.navigationSection
                navigationOrderStart: undoHistoryPanel.contentNavigationPanelOrderStart
            }
        },
        
        // =============================================
        // Horizontal Panels
        // =============================================

        DockPanel {
            id: mixerPanel

            defaultFloating: true
            floatable: true
            height: 368
            maximumHeight: floating ? root.panelMaxDimension : root.horizontalPanelMaxHeight
            minimumHeight: root.horizontalPanelMinHeight
            minimumWidth: root.panelMinDimension
            objectName: root.pageModel.mixerPanelId
            title: qsTranslate("appshell", "Mixer")
            maximumWidth: root.panelMaxDimension
            groupName: root.horizontalPanelsGroup

            //! NOTE: hidden by default
            visible: false
            location: Location.Bottom
            dropDestinations: root.horizontalPanelDropDestinations
            navigationSection: root.navigationPanelSec(mixerPanel.location)

            MixerPanel {
                id: mixerPanelComponent
                navigationSection: mixerPanel.navigationSection

                contentNavigationPanelOrderStart: mixerPanel.contentNavigationPanelOrderStart

                Component.onCompleted: {
                    mixerPanel.contextMenuModel = mixerPanelComponent.contextMenuModel;
                    mixerPanel.toolbarComponent = mixerPanelComponent.toolbarComponent;
                }
                Component.onDestruction: {
                    mixerPanel.contextMenuModel = null
                    mixerPanel.toolbarComponent = null
                }
                onResizeRequested: function (newWidth, newHeight) {
                    mixerPanel.resize(mixerPanel.floating ? newWidth : mixerPanel.width, newHeight);
                }

                Connections {
                    target: mixerPanel
                    function onPanelShown() {
                        Qt.callLater(mixerPanelComponent.resizePanelToContent);
                    }
                }
            }
        },
        DockPanel {
            id: pianoKeyboardPanel

            dropDestinations: root.horizontalPanelDropDestinations
            groupName: "pianoKeyboard"
            height: 200
            location: Location.Top
            maximumHeight: root.horizontalPanelMaxHeight
            maximumWidth: root.panelMaxDimension
            minimumHeight: root.horizontalPanelMinHeight
            minimumWidth: root.panelMinDimension
            navigationSection: root.navigationPanelSec(pianoKeyboardPanel.location)
            objectName: root.pageModel.pianoKeyboardPanelId
            title: qsTranslate("appshell", "Piano keyboard")
            visible: false

            PianoKeyboardPanel {
                id: pianoKeyboardContent

                function fitPanel() {
                    if (fittedHeight > 0) {
                        pianoKeyboardPanel.resize(pianoKeyboardPanel.width, fittedHeight);
                    }
                }

                contentNavigationPanelOrderStart: pianoKeyboardPanel.contentNavigationPanelOrderStart
                navigationSection: pianoKeyboardPanel.navigationSection

                Component.onCompleted: {
                    pianoKeyboardPanel.contextMenuModel = contextMenuModel;
                }
                onFittedHeightChanged: fitPanel()

                Connections {
                    function onPanelShown() {
                        pianoKeyboardContent.fitPanel();
                    }

                    target: pianoKeyboardPanel
                }
            }
        },
        DockPanel {
            id: navigatorPanel

            defaultFloating: true
            fitFloatingContent: true
            floatable: true
            height: root.horizontalPanelMinHeight
            location: Location.Bottom
            maximumHeight: Math.max(root.panelMaxDimension, naturalContentSize.height)
            maximumWidth: Math.max(root.panelMaxDimension, naturalContentSize.width)
            minimumHeight: root.panelMinDimension
            minimumWidth: root.panelMinDimension
            navigationSection: root.navigationPanelSec(navigatorPanel.location)
            objectName: root.pageModel.navigatorPanelId
            title: qsTranslate('appshell', 'Navigator')
            visible: false
            width: root.verticalPanelDefaultWidth

            Item {
                clip: true
                implicitHeight: navigator.implicitHeight
                implicitWidth: navigator.implicitWidth

                NotationNavigator {
                    id: navigator

                    // root.notationView is the score's paint view itself, and may still be null when this panel loads
                    readonly property rect sourceViewport: root.notationView ? root.notationView.liteViewport : Qt.rect(0, 0,
                                                                                                                        0, 0)

                    anchors.fill: parent
                    fitFullContent: true
                    objectName: 'MainNotationViewNavigator'

                    Component.onCompleted: {
                        load();
                        setCursorRect(sourceViewport);
                    }
                    onMoveNotationRequested: function (dx, dy) {
                        if (root.notationView) {
                            root.moveCanvasRequested(dx, dy);
                        }
                    }
                    onSourceViewportChanged: setCursorRect(sourceViewport)
                }
            }
        },
        DockPanel {
            id: timelinePanel

            defaultFloating: true
            dropDestinations: root.horizontalPanelDropDestinations
            fitFloatingContent: true
            floatable: true
            groupName: root.horizontalPanelsGroup
            height: 200
            location: Location.Bottom
            maximumHeight: floating ? Math.max(root.panelMaxDimension, naturalContentSize.height) :
                                      root.horizontalPanelMaxHeight
            maximumWidth: Math.max(root.panelMaxDimension, naturalContentSize.width)
            minimumHeight: floating ? root.panelMinDimension : root.horizontalPanelMinHeight
            minimumWidth: root.panelMinDimension
            navigationSection: root.navigationPanelSec(timelinePanel.location)
            objectName: root.pageModel.timelinePanelId
            title: qsTranslate("appshell", "Timeline")

            //! NOTE: hidden by default
            visible: false

            Timeline {
                navigationSection: timelinePanel.navigationSection
                contentNavigationPanelOrderStart: timelinePanel.contentNavigationPanelOrderStart
            }
        },
        DockPanel {
            id: drumsetPanel

            closable: false
            defaultFloating: true
            fitFloatingContent: true
            floatable: true
            height: 64
            location: Location.Bottom
            maximumHeight: floating ? Math.max(root.panelMaxDimension, naturalContentSize.height) : 64
            maximumWidth: Math.max(root.panelMaxDimension, naturalContentSize.width)
            minimumHeight: floating ? root.panelMinDimension : 64
            minimumWidth: root.panelMinDimension
            navigationSection: root.navigationPanelSec(drumsetPanel.location)
            objectName: root.pageModel.drumsetPanelName()
            title: qsTrc("appshell", "Drumset tools")

            //! NOTE: hidden by default
            visible: false

            DrumsetPanel {
                navigationSection: drumsetPanel.navigationSection
                contentNavigationPanelOrderStart: drumsetPanel.contentNavigationPanelOrderStart
            }
        },
        DockPanel {
            id: percussionPanel

            defaultFloating: true
            fitFloatingContent: true
            floatable: true
            height: 200
            maximumHeight: floating ? Math.max(root.panelMaxDimension, naturalContentSize.height) :
                                      root.horizontalPanelMaxHeight
            maximumWidth: Math.max(root.panelMaxDimension, naturalContentSize.width)
            minimumHeight: floating ? root.panelMinDimension : root.horizontalPanelMinHeight
            minimumWidth: root.panelMinDimension
            objectName: root.pageModel.percussionPanelId
            title: qsTranslate("appshell", "Percussion")
            groupName: root.horizontalPanelsGroup

            //! NOTE: hidden by default
            visible: false
            location: Location.Bottom
            dropDestinations: root.horizontalPanelDropDestinations
            navigationSection: root.navigationPanelSec(percussionPanel.location)

            PercussionPanel {
                id: percussionComponent
                navigationSection: percussionPanel.navigationSection

                contentNavigationPanelOrderStart: percussionPanel.contentNavigationPanelOrderStart

                Component.onCompleted: {
                    percussionPanel.toolbarComponent = toolbarComponent
                }
                Component.onDestruction: {
                    percussionPanel.toolbarComponent = null
                }
                onResizeRequested: function (newWidth, newHeight) {
                    if (!percussionPanel.floating) {
                    percussionPanel.resize(newWidth, newHeight)
                    }
                }

                Connections {
                    target: percussionPanel
                    function onPanelShown() {
                        if (!percussionPanel.floating) {
                        percussionComponent.resizePanelToContentHeight()
                    }
                    }
                }
            }
        }
    ]
    statusBar: DockStatusBar {
        navigationSection: content.navigationSection
        objectName: root.pageModel.statusBarId
        visible: false

        NotationStatusBar {
            id: content
        }
    }
    toolBars: [
        DockToolBar {
            id: noteInputBar

            defaultFloating: true
            dropDestinations: [root.toolBarTopDropDestination, root.toolBarBottomDropDestination,
                root.toolBarLeftDropDestination, root.toolBarRightDropDestination]
            floatable: true
            objectName: root.pageModel.noteInputBarId
            title: qsTranslate("appshell", "Note input")

            // Hidden on open: the score view starts as the sheet alone
            visible: false
            thickness: orientation === Qt.Horizontal ? 40 : 76
            resizable: !floating
            navigationSection: root.noteInputKeyNavSec

            NoteInputBar {
                orientation: noteInputBar.orientation
                floating: noteInputBar.floating
                maximumWidth: noteInputBar.width
                maximumHeight: noteInputBar.height
                navigationPanel.section: noteInputBar.navigationSection
                navigationPanel.order: 1
            }
                    }
    ]

    onInited: {
        Qt.callLater(notationPageModel.init);
    }
}
