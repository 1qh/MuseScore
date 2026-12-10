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
        enabled: root.visible
        name: "NavigationBottomPanel"
        order: 7
    }
    property NavigationSection keynavLeftPanelSec: NavigationSection {
        enabled: root.visible
        name: "NavigationLeftPanel"
        order: 4
    }
    property NavigationSection keynavRightPanelSec: NavigationSection {
        enabled: root.visible
        name: "NavigationRightPanel"
        order: 6
    }
    property NavigationSection keynavTopPanelSec: NavigationSection {
        enabled: root.visible
        name: "NavigationTopPanel"
        order: 3
    }
    property var notationView: null
    property NavigationSection noteInputKeyNavSec: NavigationSection {
        name: "NoteInputSection"
        order: 2
    }
    property NotationPageModel pageModel: NotationPageModel {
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

    function navigationPanelSec(location) {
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

        isBraillePanelVisible: root.pageModel.isBraillePanelVisible
        isMainView: true
        isNavigatorVisible: false
        name: "MainNotationView"

        Component.onCompleted: {
            root.notationView = notationView.paintView;

            root.setDefaultNavigationControl(notationView.defaultNavigationControl);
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
            title: qsTrc("appshell", "Notation toolbar")

            // Hidden on open: the score view starts as the sheet alone
            visible: false

            NotationToolBar {
                navigationPanel.order: 2
                navigationPanel.section: notationToolBar.navigationSection
            }
        },
        DockToolBar {
            id: playbackToolBar

            alignment: DockToolBarAlignment.Right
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
            objectName: root.pageModel.playbackToolBarName()
            resizable: !floating
            separatorsVisible: false
            title: qsTrc("appshell", "Playback controls")

            // Hidden on open: the score view starts as the sheet alone
            visible: false

            PlaybackToolBar {
                floating: playbackToolBar.floating
                navigationPanelOrder: 3
                navigationPanelSection: playbackToolBar.navigationSection
            }
        },
        DockToolBar {
            id: extDockToolBar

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
            objectName: root.pageModel.extensionsToolBarName()
            orientation: Qt.Horizontal
            resizable: !floating
            separatorsVisible: false
            title: qsTrc("appshell", "Extensions toolbar")

            // Hidden on open: the score view starts as the sheet alone
            visible: false

            ExtensionsToolBar {
                id: extToolBar

                navigationPanel.order: 4
                navigationPanel.section: extDockToolBar.navigationSection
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
            title: qsTrc("appshell", "Undo/redo")

            // Hidden on open: the score view starts as the sheet alone
            visible: false

            UndoRedoToolBar {
                navigationPanel.order: 5
                navigationPanel.section: undoRedoToolBar.navigationSection
            }
        }
    ]
    panels: [
        DockPanel {
            id: palettesPanel

            defaultFloating: true
            dropDestinations: root.verticalPanelDropDestinations
            fitFloatingContent: true
            floatable: true
            groupName: root.verticalPanelsGroup
            maximumHeight: Math.max(root.panelMaxDimension, naturalContentSize.height)
            maximumWidth: floating ? Math.max(root.panelMaxDimension, naturalContentSize.width) :
                                     root.verticalPanelDefaultWidth
            minimumHeight: root.panelMinDimension
            minimumWidth: floating ? root.panelMinDimension : root.verticalPanelDefaultWidth
            navigationSection: root.navigationPanelSec(palettesPanel.location)
            objectName: root.pageModel.palettesPanelName()
            title: qsTrc("appshell", "Palettes")

            // Hidden on open: the score view starts as the sheet alone
            visible: false
            width: root.verticalPanelDefaultWidth

            PalettesPanel {
                navigationOrderStart: palettesPanel.contentNavigationPanelOrderStart
                navigationSection: palettesPanel.navigationSection

                Component.onCompleted: {
                    palettesPanel.contextMenuModel = contextMenuModel;
                }
            }
        },
        DockPanel {
            id: layoutPanel

            defaultFloating: true
            dropDestinations: root.verticalPanelDropDestinations
            fitFloatingContent: true
            floatable: true
            groupName: root.verticalPanelsGroup
            maximumHeight: Math.max(root.panelMaxDimension, naturalContentSize.height)
            maximumWidth: floating ? Math.max(root.panelMaxDimension, naturalContentSize.width) :
                                     root.verticalPanelDefaultWidth
            minimumHeight: root.panelMinDimension
            minimumWidth: floating ? root.panelMinDimension : root.verticalPanelDefaultWidth
            navigationSection: root.navigationPanelSec(layoutPanel.location)
            objectName: root.pageModel.layoutPanelName()
            title: qsTrc("appshell", "Layout")

            // Hidden on open: the score view starts as the sheet alone
            visible: false
            width: root.verticalPanelDefaultWidth

            LayoutPanel {
                navigationOrderStart: layoutPanel.contentNavigationPanelOrderStart
                navigationSection: layoutPanel.navigationSection

                Component.onCompleted: {
                    layoutPanel.contextMenuModel = contextMenuModel;
                }
            }
        },
        DockPanel {
            id: inspectorPanel

            defaultFloating: true
            dropDestinations: root.verticalPanelDropDestinations
            floatable: true
            groupName: root.verticalPanelsGroup
            maximumHeight: root.panelMaxDimension
            maximumWidth: floating ? root.panelMaxDimension : root.verticalPanelDefaultWidth
            minimumHeight: root.panelMinDimension
            minimumWidth: root.verticalPanelDefaultWidth
            navigationSection: root.navigationPanelSec(inspectorPanel.location)
            objectName: root.pageModel.inspectorPanelName()
            title: qsTrc("appshell", "Properties")

            // Hidden on open: the score view starts as the sheet alone
            visible: false
            width: root.verticalPanelDefaultWidth

            InspectorForm {
                navigationOrderStart: inspectorPanel.contentNavigationPanelOrderStart
                navigationSection: inspectorPanel.navigationSection
                notationView: root.notationView
            }
        },
        DockPanel {
            id: selectionFilterPanel

            defaultFloating: true
            dropDestinations: root.verticalPanelDropDestinations
            fitFloatingContent: true
            floatable: true
            groupName: root.verticalPanelsGroup
            maximumHeight: Math.max(root.panelMaxDimension, naturalContentSize.height)
            maximumWidth: floating ? Math.max(root.panelMaxDimension, naturalContentSize.width) :
                                     root.verticalPanelDefaultWidth
            minimumHeight: root.panelMinDimension
            minimumWidth: floating ? root.panelMinDimension : root.verticalPanelDefaultWidth
            navigationSection: root.navigationPanelSec(selectionFilterPanel.location)
            objectName: root.pageModel.selectionFiltersPanelName()
            title: qsTrc("appshell", "Selection filter")

            //! NOTE: hidden by default
            visible: false
            width: root.verticalPanelDefaultWidth

            SelectionFilterPanel {
                navigationOrderStart: selectionFilterPanel.contentNavigationPanelOrderStart
                navigationSection: selectionFilterPanel.navigationSection
            }
        },
        DockPanel {
            id: undoHistoryPanel

            defaultFloating: true
            dropDestinations: root.verticalPanelDropDestinations
            fitFloatingContent: true
            floatable: true
            groupName: root.verticalPanelsGroup
            location: Location.Right
            maximumHeight: Math.max(root.panelMaxDimension, naturalContentSize.height)
            maximumWidth: floating ? Math.max(root.panelMaxDimension, naturalContentSize.width) :
                                     root.verticalPanelDefaultWidth
            minimumHeight: root.panelMinDimension
            minimumWidth: floating ? root.panelMinDimension : root.verticalPanelDefaultWidth
            navigationSection: root.navigationPanelSec(undoHistoryPanel.location)
            objectName: root.pageModel.undoHistoryPanelName()
            title: qsTrc("notation", "History")

            //! NOTE: hidden by default
            visible: false
            width: root.verticalPanelDefaultWidth

            UndoHistoryPanel {
                navigationOrderStart: undoHistoryPanel.contentNavigationPanelOrderStart
                navigationSection: undoHistoryPanel.navigationSection
            }
        },

        // =============================================
        // Horizontal Panels
        // =============================================

        DockPanel {
            id: mixerPanel

            defaultFloating: true
            dropDestinations: root.horizontalPanelDropDestinations
            floatable: true
            groupName: root.horizontalPanelsGroup
            height: 368
            location: Location.Bottom
            maximumHeight: floating ? root.panelMaxDimension : root.horizontalPanelMaxHeight
            maximumWidth: root.panelMaxDimension
            minimumHeight: root.horizontalPanelMinHeight
            minimumWidth: root.panelMinDimension
            navigationSection: root.navigationPanelSec(mixerPanel.location)
            objectName: root.pageModel.mixerPanelName()
            title: qsTrc("appshell", "Mixer")

            //! NOTE: hidden by default
            visible: false

            MixerPanel {
                id: mixerPanelComponent

                contentNavigationPanelOrderStart: mixerPanel.contentNavigationPanelOrderStart
                navigationSection: mixerPanel.navigationSection

                Component.onCompleted: {
                    mixerPanel.contextMenuModel = contextMenuModel;
                    mixerPanel.toolbarComponent = toolbarComponent;
                }
                Component.onDestruction: {
                    mixerPanel.contextMenuModel = null;
                    mixerPanel.toolbarComponent = null;
                }
                onResizeRequested: function (newWidth, newHeight) {
                    mixerPanel.resize(mixerPanel.floating ? newWidth : mixerPanel.width, newHeight);
                }

                Connections {
                    function onPanelShown() {
                        Qt.callLater(mixerPanelComponent.resizePanelToContent);
                    }

                    target: mixerPanel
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
            objectName: root.pageModel.pianoKeyboardPanelName()
            title: qsTrc("appshell", "Piano keyboard")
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
            objectName: root.pageModel.navigatorPanelName()
            title: qsTrc('appshell', 'Navigator')
            visible: false
            width: root.verticalPanelDefaultWidth

            Item {
                clip: true
                implicitHeight: navigator.implicitHeight
                implicitWidth: navigator.implicitWidth

                NotationNavigator {
                    id: navigator

                    // root.notationView is the score's paint view itself, and may still be null when this panel loads
                    readonly property rect sourceViewport: root.notationView ? root.notationView.viewport : Qt.rect(0, 0, 0,
                                                                                                                    0)

                    anchors.fill: parent
                    fitFullContent: true
                    objectName: 'MainNotationViewNavigator'

                    Component.onCompleted: {
                        load();
                        setCursorRect(sourceViewport);
                    }
                    onMoveNotationRequested: function (dx, dy) {
                        if (root.notationView) {
                            root.notationView.moveCanvas(dx, dy);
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
            objectName: root.pageModel.timelinePanelName()
            title: qsTrc("appshell", "Timeline")

            //! NOTE: hidden by default
            visible: false

            Timeline {
                contentNavigationPanelOrderStart: timelinePanel.contentNavigationPanelOrderStart
                navigationSection: timelinePanel.navigationSection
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
                contentNavigationPanelOrderStart: drumsetPanel.contentNavigationPanelOrderStart
                navigationSection: drumsetPanel.navigationSection
            }
        },
        DockPanel {
            id: percussionPanel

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
            navigationSection: root.navigationPanelSec(percussionPanel.location)
            objectName: root.pageModel.percussionPanelName()
            title: qsTrc("appshell", "Percussion")

            //! NOTE: hidden by default
            visible: false

            PercussionPanel {
                id: percussionComponent

                contentNavigationPanelOrderStart: percussionPanel.contentNavigationPanelOrderStart
                navigationSection: percussionPanel.navigationSection

                Component.onCompleted: {
                    percussionPanel.toolbarComponent = toolbarComponent;
                }
                Component.onDestruction: {
                    percussionPanel.toolbarComponent = null;
                }
                onResizeRequested: function (newWidth, newHeight) {
                    if (!percussionPanel.floating) {
                        percussionPanel.resize(newWidth, newHeight);
                    }
                }

                Connections {
                    function onPanelShown() {
                        if (!percussionPanel.floating) {
                            percussionComponent.resizePanelToContentHeight();
                        }
                    }

                    target: percussionPanel
                }
            }
        }
    ]
    statusBar: DockStatusBar {
        navigationSection: content.navigationSection
        objectName: root.pageModel.statusBarName()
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
            navigationSection: root.noteInputKeyNavSec
            objectName: root.pageModel.noteInputBarName()
            resizable: !floating
            thickness: orientation === Qt.Horizontal ? 40 : 76
            title: qsTrc("appshell", "Note input")

            // Hidden on open: the score view starts as the sheet alone
            visible: false

            NoteInputBar {
                floating: noteInputBar.floating
                maximumHeight: noteInputBar.height
                maximumWidth: noteInputBar.width
                navigationPanel.order: 1
                navigationPanel.section: noteInputBar.navigationSection
                orientation: noteInputBar.orientation
            }
        }
    ]

    onInited: {
        Qt.callLater(pageModel.init);
    }
}
