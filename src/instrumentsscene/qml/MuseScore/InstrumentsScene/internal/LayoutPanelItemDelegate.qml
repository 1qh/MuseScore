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

import Muse.Ui
import Muse.UiComponents
import Muse.UiComponents.LegacyTreeView

import MuseScore.InstrumentsScene

FocusableControl {
    id: root

    required property int depth
    property string filterKey
    readonly property bool isExpandable: item && item.isExpandable
    required property bool isExpanded
    property alias isPopupOpened: popupLoader.isPopupOpened
    readonly property bool isSelectable: item && item.isSelectable
    readonly property bool isSelected: item && item.isSelected
    required property AbstractLayoutPanelTreeItem item
    required property var modelIndex
    readonly property bool settingsAvailable: item && item.settingsAvailable
    readonly property bool settingsEnabled: item && item.settingsEnabled
    property int sideMargin: 0
    required property LegacyTreeView treeView
    readonly property int type: item ? item.type : LayoutPanelItemType.UNDEFINED

    signal changeVisibilityOfSelectedRowsRequested(bool visible)
    signal changeVisibilityRequested(var modelIndex, bool visible)
    signal clicked(var mouse)
    signal doubleClicked(var mouse)
    signal dragStarted
    signal dropped
    signal removeSelectionRequested

    Drag.active: prv.dragged && root.isSelectable
    Drag.hotSpot.x: width / 2
    Drag.hotSpot.y: height / 2
    Drag.keys: [root.filterKey]
    Drag.source: root
    anchors.horizontalCenter: parent ? parent.horizontalCenter : undefined
    anchors.verticalCenter: parent ? parent.verticalCenter : undefined
    focusBorder.drawOutsideParent: false
    height: parent ? parent.height : implicitHeight
    implicitHeight: 38
    implicitWidth: visibilityControls.implicitWidth + 2 * root.sideMargin
    mouseArea.drag.axis: Drag.YAxis
    mouseArea.drag.target: root
    mouseArea.enabled: root.isSelectable
    mouseArea.hoverEnabled: root.visible
    mouseArea.preventStealing: true
    mouseArea.propagateComposedEvents: true
    navigation.accessible.name: visibilityControls.title
    navigation.accessible.role: MUAccessible.ListItem
    navigation.column: 0
    navigation.name: "LayoutPanelItemDelegate"
    width: parent ? parent.width : implicitWidth

    background.states: [
        State {
            name: "HOVERED"
            when: root.mouseArea.containsMouse && !root.mouseArea.pressed && !root.isSelected && !prv.dragged

            PropertyChanges {
                color: ui.theme.buttonColor
                opacity: ui.theme.buttonOpacityHover
                target: root.background
            }
        },
        State {
            name: "PRESSED"
            when: root.mouseArea.pressed && !root.isSelected && !prv.dragged

            PropertyChanges {
                color: ui.theme.buttonColor
                opacity: ui.theme.buttonOpacityHit
                target: root.background
            }
        },
        State {
            name: "SELECTED"
            when: root.isSelected && !root.mouseArea.containsMouse && !root.mouseArea.pressed

            PropertyChanges {
                color: ui.theme.accentColor
                opacity: ui.theme.accentOpacityNormal
                target: root.background
            }
        },
        State {
            name: "SELECTED_HOVERED"
            when: root.isSelected && root.mouseArea.containsMouse && !root.mouseArea.pressed

            PropertyChanges {
                color: ui.theme.accentColor
                opacity: ui.theme.accentOpacityHover
                target: root.background
            }
        },
        State {
            name: "SELECTED_PRESSED"
            when: root.isSelected && root.mouseArea.pressed

            PropertyChanges {
                color: ui.theme.accentColor
                opacity: ui.theme.accentOpacityHit
                target: root.background
            }
        },
        State {
            name: "PART_EXPANDED"
            when: root.isExpanded && !root.isSelected && root.type === LayoutPanelItemType.PART

            PropertyChanges {
                color: ui.theme.textFieldColor
                opacity: 1
                target: root.background
            }
        },
        State {
            name: "PARENT_EXPANDED"
            when: root.visible && !root.isSelected && (root.type === LayoutPanelItemType.INSTRUMENT || root.type
                                                       === LayoutPanelItemType.STAFF)

            PropertyChanges {
                color: ui.theme.textFieldColor
                opacity: 1
                target: root.background
            }
        }
    ]
    Behavior on opacity {
        enabled: root.depth !== 0

        NumberAnimation {
            duration: 150
        }
    }
    states: [
        State {
            name: "DRAGGED"
            when: prv.dragged

            ParentChange {
                parent: root.treeView.contentItem
                target: root
            }
            PropertyChanges {
                target: shadow
                visible: true
            }
            AnchorChanges {
                target: root

                anchors {
                    horizontalCenter: undefined
                    verticalCenter: undefined
                }
            }
        }
    ]

    Keys.onShortcutOverride: function (event) {
        switch (event.key) {
        case Qt.Key_Backspace:
        case Qt.Key_Delete:
            event.accepted = true;
            root.removeSelectionRequested();
            break;
        default:
            break;
        }
    }
    mouseArea.onClicked: function (mouse) {
        root.clicked(mouse);
    }
    mouseArea.onDoubleClicked: function (mouse) {
        root.doubleClicked(mouse);
    }
    onNavigationTriggered: {
        root.clicked(null);
    }
    onVisibleChanged: {
        if (visible) {
            opacity = 1.0;
        } else {
            opacity = 0.0;
        }
    }

    QtObject {
        id: prv

        property bool dragged: root.mouseArea.drag.active && root.mouseArea.pressed

        onDraggedChanged: {
            if (dragged) {
                root.dragStarted();
                if (root.isExpanded) {
                    root.treeView.collapse(root.modelIndex);
                }
            } else {
                root.dropped();
            }
        }
    }
    StyledRectangularShadow {
        id: shadow

        anchors.fill: root.background
        visible: false
        z: -1
    }
    Loader {
        id: popupLoader

        readonly property bool isPopupOpened: Boolean(openedPopup) && openedPopup.isOpened
        readonly property StyledPopupView openedPopup: popupLoader.item as StyledPopupView

        function closeOpenedPopup() {
            if (isPopupOpened) {
                openedPopup.close();
            }
        }
        function openPopup(comp: Component, btn: FlatButton, item) {
            popupLoader.sourceComponent = comp;
            if (!openedPopup) {
                return;
            }

            openedPopup.parent = btn;
            openedPopup.needActiveFirstItem = btn.navigation.highlight;

            openedPopup.load(item);

            openedPopup.closed.connect(function () {
                sourceComponent = null;
            });

            openedPopup.open();
        }
    }
    Component {
        id: instrumentSettingsComp

        InstrumentSettingsPopup {
            onReplaceInstrumentRequested: {
                // The popup would close when the dialog to select the new
                // instrument is shown; when it closes, it is unloaded, i.e.
                // deleted, which means that it is deleted while a signal
                // handler inside it is being executed. This causes a crash.
                // To prevent that, let the popup close itself, and perform the
                // actual operation "later", i.e. not (directly or indirectly)
                // inside the signal handler in the popup.
                Qt.callLater((root.item as PartTreeItem).replaceInstrument);
            }
            onResetAllFormattingRequested: {
                // Same as above
                Qt.callLater((root.item as PartTreeItem).resetAllFormatting);
            }
        }
    }
    Component {
        id: staffSettingsComp

        StaffSettingsPopup {
        }
    }
    Component {
        id: systemObjectsLayerSettingsComp

        SystemObjectsLayerSettingsPopup {
        }
    }
    VisibilityControls {
        id: visibilityControls

        anchors.fill: parent
        anchors.leftMargin: root.sideMargin
        anchors.rightMargin: root.sideMargin
        expandableDepth: root.depth
        isExpandable: root.isExpandable
        isExpanded: root.isExpanded
        isRootControl: Boolean(root.item) && root.type === LayoutPanelItemType.PART
        isVisible: Boolean(root.item) && root.item.isVisible
        navigationPanel: root.navigation.panel
        navigationRow: root.navigation.row
        showDashIcon: root.type === LayoutPanelItemType.SYSTEM_OBJECTS_LAYER
        title: root.item ? root.item.title : ""
        useVisibilityButton: root.type !== LayoutPanelItemType.SYSTEM_OBJECTS_LAYER

        onExpandButtonClicked: function (expand) {
            if (expand) {
                root.treeView.expand(root.modelIndex);
            } else {
                root.treeView.collapse(root.modelIndex);
            }
        }
        onVisibilityButtonClicked: function (isVisible) {
            if (root.isSelected) {
                root.changeVisibilityOfSelectedRowsRequested(!isVisible);
            } else {
                root.changeVisibilityRequested(root.modelIndex, !isVisible);
            }
        }

        FlatButton {
            id: settingsButton

            enabled: root.visible && root.settingsEnabled
            icon: IconCode.SETTINGS_COG
            navigation.accessible.name: qsTrc("layoutpanel", "Settings")
            navigation.column: 3
            navigation.panel: visibilityControls.navigationPanel
            navigation.row: visibilityControls.navigationRow
            objectName: "SettingsBtn"
            visible: root.settingsAvailable

            Behavior on opacity {
                NumberAnimation {
                    duration: 150
                }
            }

            onClicked: {
                if (popupLoader.isPopupOpened) {
                    popupLoader.closeOpenedPopup();
                    return;
                }

                let comp = null;
                let item = {};

                if (root.type === LayoutPanelItemType.PART) {
                    comp = instrumentSettingsComp;

                    item["partId"] = root.item.id;
                    item["instrumentId"] = (root.item as PartTreeItem).instrumentId();
                } else if (root.type === LayoutPanelItemType.STAFF) {
                    comp = staffSettingsComp;

                    item["id"] = root.item.id;
                } else if (root.type == LayoutPanelItemType.SYSTEM_OBJECTS_LAYER) {
                    comp = systemObjectsLayerSettingsComp;

                    item["staffId"] = (root.item as SystemObjectsLayerTreeItem).staffId();
                }

                popupLoader.openPopup(comp, this, item);
            }
        }
    }
}
