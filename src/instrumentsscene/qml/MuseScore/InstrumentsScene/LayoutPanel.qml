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
import Muse.UiComponents.LegacyTreeView
import MuseScore.InstrumentsScene

import "internal"

Item {
    id: root

    property alias contextMenuModel: contextMenuModel
    final readonly property AbstractMenuModel menuModel: contextMenuModel
    property int navigationOrderStart: 1
    property NavigationSection navigationSection: null

    function contentWidthHint(item) {
        if (item.naturalWidth !== undefined) {
            return item.naturalWidth;
        }
        let result = 0;
        for (const child of item.children) {
            result = Math.max(result, contentWidthHint(child));
        }
        return result;
    }

    implicitHeight: controlPanel.implicitHeight + contentColumn.spacing + (layoutPanelTreeView.visible
                                                                           ? layoutPanelTreeView.flickableItem.count
                                                                             * layoutPanelTreeView.delegateHeight :
                                                                             emptyHint.implicitHeight + 12)
    implicitWidth: Math.max(controlPanel.implicitWidth + 2 * contentColumn.sideMargin, contentWidthHint(
                                layoutPanelTreeView.flickableItem.contentItem))

    Component.onCompleted: {
        contextMenuModel.load();
    }
    onVisibleChanged: {
        treeModel.setLayoutPanelVisible(root.visible)
    }

    Rectangle {
        id: background

        anchors.fill: parent
        color: ui.theme.backgroundPrimaryColor

        MouseArea {
            anchors.fill: parent

            onClicked: {
                treeModel.clearSelection()
            }
        }
    }
    LayoutPanelContextMenuModel {
        id: contextMenuModel

        onExpandCollapseAllRequested: function (expand) {
            layoutPanelTreeView.expandCollapseAll(expand)
        }
    }
    QtObject {
        id: prv

        property string currentItemNavigationName: ""
    }
    ColumnLayout {
        id: contentColumn

        readonly property int sideMargin: 12

        anchors.fill: parent
        spacing: sideMargin

        LayoutControlPanel {
            id: controlPanel

            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            Layout.leftMargin: contentColumn.sideMargin
            Layout.rightMargin: contentColumn.sideMargin
            isAddingAvailable: treeModel.isAddingAvailable
            isAddingSystemMarkingsAvailable: treeModel.isAddingSystemMarkingsAvailable
            isMovingDownAvailable: treeModel.isMovingDownAvailable
            isMovingUpAvailable: treeModel.isMovingUpAvailable
            isRemovingAvailable: treeModel.isRemovingAvailable
            navigation.order: root.navigationOrderStart
            navigation.section: root.navigationSection
            selectedItemsType: treeModel.selectedItemsType

            onAddInstrumentRequested: {
                treeModel.addInstruments()
            }
            onAddSystemMarkingsRequested: {
                treeModel.addSystemMarkings()
            }
            onMoveDownRequested: {
                treeModel.moveSelectedRowsDown();
            }
            onMoveUpRequested: {
                treeModel.moveSelectedRowsUp()
            }
            onRemovingRequested: {
                treeModel.removeSelectedRows()
            }
        }
        StyledTextLabel {
            id: emptyHint

            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            Layout.topMargin: 12
            text: {
                if (treeModel.addInstrumentsKeyboardShortcut) {
                    //: Keep in sync with the text of the "Add" button at the top of the Layout panel (LayoutControlPanel.qml)
                    return qsTranslate("layoutpanel",
                                       "There are no instruments in your score. To choose some, press <b>Add</b>, or use the keyboard shortcut %1.").arg(
                                "<b>" + treeModel.addInstrumentsKeyboardShortcut + "</b>");
                } else {
                    //: Keep in sync with the text of the "Add" button at the top of the Layout panel (LayoutControlPanel.qml)
                    return qsTranslate("layoutpanel",
                                       "There are no instruments in your score. To choose some, press <b>Add</b>.");
                }
            }
            verticalAlignment: Qt.AlignTop
            visible: treeModel.isEmpty && treeModel.isAddingAvailable
            wrapMode: Text.WordWrap
        }
        LegacyTreeView {
            id: layoutPanelTreeView

            readonly property real delegateHeight: 38
            property NavigationPanel navigationTreePanel: NavigationPanel {
                name: "LayoutPanelTree"
                section: root.navigationSection
                direction: NavigationPanel.Both
                enabled: layoutPanelTreeView.enabled && layoutPanelTreeView.visible
                order: controlPanel.navigation.order + 1

                onNavigationEvent: function (event) {
                    if (event.type === NavigationEvent.AboutActive) {
                        event.setData("controlName", prv.currentItemNavigationName);
                    }
                }
            }

            function expandCollapseAll(expand) {
                for (let row = 0; row < layoutPanelTreeView.model.rowCount(); ++row) {
                    const modelIndex = layoutPanelTreeView.model.index(row, 0);
                    const item = layoutPanelTreeView.model.modelIndexToItem(modelIndex);
                    if (item.isExpandable) {
                        if (expand) {
                            layoutPanelTreeView.expand(modelIndex)
                        } else {
                            layoutPanelTreeView.collapse(modelIndex)
                        }
                    }
                }
                flickableItem.returnToBounds();
            }
            function isControl(itemType) {
                return itemType === LayoutPanelItemType.CONTROL_ADD_STAFF;
            }
            function scrollToFocusedItem(focusedIndex) {
                let targetScrollPosition = focusedIndex * layoutPanelTreeView.delegateHeight
                let visibleAreaEnd = flickableItem.contentY + flickableItem.height

                if (targetScrollPosition + layoutPanelTreeView.delegateHeight > visibleAreaEnd) {
                    flickableItem.contentY = Math.min(targetScrollPosition + layoutPanelTreeView.delegateHeight
                                                      - flickableItem.height, flickableItem.contentHeight
                                                      - flickableItem.height);
                } else if (targetScrollPosition < flickableItem.contentY) {
                    flickableItem.contentY = Math.max(targetScrollPosition, 0)
                }
            }

            Layout.fillHeight: true
            Layout.fillWidth: true
            alternatingRowColors: false
            flickableItem.displayMarginBeginning: flickableItem.contentHeight
            flickableItem.displayMarginEnd: flickableItem.contentHeight
            headerVisible: false
            selection: treeModel ? treeModel.selectionModel() : null
            visible: !treeModel.isEmpty

            itemDelegate: DropArea {
                id: dropArea

                readonly property real naturalWidth: treeItemDelegateLoader.item
                                                     ? treeItemDelegateLoader.item.implicitWidth : 0

                onEntered: function (drag) {
                    const draggedItem = drag.source as LayoutPanelItemDelegate;
                    if (!draggedItem) {
                        return;
                    }

                    if (styleData.index === draggedItem.modelIndex || !styleData.value.canAcceptDrop(draggedItem.item)) {
                        return;
                    }

                    if (draggedItem.modelIndex.row < 0 || styleData.index.row < 0) {
                        return;
                    }

                    Qt.callLater(treeModel.moveRows, draggedItem.modelIndex.parent, draggedItem.modelIndex.row, 1,
                                 styleData.index.parent, styleData.index.row);
                }

                Loader {
                    id: treeItemDelegateLoader

                    property int delegateType: model ? model.item.type : LayoutPanelItemType.UNDEFINED

                    height: parent.height
                    sourceComponent: layoutPanelTreeView.isControl(delegateType) ? controlItemDelegateComponent :
                                                                                   treeItemDelegateComponent
                    width: parent.width

                    Component {
                        id: treeItemDelegateComponent

                        LayoutPanelItemDelegate {
                            id: itemDelegate

                            treeView: layoutPanelTreeView
                            item: model?.item ?? null
                            modelIndex: styleData.index
                            depth: styleData.depth
                            isExpanded: styleData.isExpanded

                            sideMargin: contentColumn.sideMargin

                            navigation.name: item?.title || "LayoutPanelItemDelegate"
                            navigation.panel: layoutPanelTreeView.navigationTreePanel
                            navigation.row: model?.index ?? 0
                            navigation.onActiveChanged: {
                                if (navigation.active) {
                                    prv.currentItemNavigationName = navigation.name
                                    layoutPanelTreeView.scrollToFocusedItem(model.index)
                                }
                            }

                            onClicked: {
                                if (itemDelegate.isSelectable) {
                                    treeModel.selectRow(styleData.index)
                                }
                            }

                            onDoubleClicked: {
                                if (!isExpandable) {
                                    return
                                }

                                if (!styleData.isExpanded) {
                                    layoutPanelTreeView.expand(styleData.index)
                                } else {
                                    layoutPanelTreeView.collapse(styleData.index)
                                }
                            }

                            onRemoveSelectionRequested: {
                                treeModel.removeSelectedRows()
                            }

                            onChangeVisibilityOfSelectedRowsRequested: function(visible) {
                                treeModel.changeVisibilityOfSelectedRows(visible);
                            }

                            onChangeVisibilityRequested: function(modelIndex, visible) {
                                treeModel.changeVisibility(modelIndex, visible)
                            }

                            onDragStarted: {
                                treeModel.startActiveDrag()
                            }

                            onDropped: {
                                treeModel.endActiveDrag()
                            }

                            onIsPopupOpenedChanged: {
                                layoutPanelTreeView.flickableItem.interactive = !itemDelegate.isPopupOpened
                            }
                        }
                    }

                    Component {
                        id: controlItemDelegateComponent

                        LayoutPanelItemControl {
                            title: model?.item?.title || ""
                            isSelected: model?.item?.isSelected || false

                            navigation.panel: layoutPanelTreeView.navigationTreePanel
                            navigation.row: model?.index || 0

                            depth: styleData.depth
                            sideMargin: contentColumn.sideMargin

                            onClicked: {
                                styleData.value.appendNewItem()
                            }
                        }
                    }
                }
            }
            model: LayoutPanelTreeModel {
                id: treeModel
            }
            style: LegacyTreeViewStyle {
                indentation: 0
                branchDelegate: null
                backgroundColor: "transparent"

                rowDelegate: Item {
                    height: layoutPanelTreeView.delegateHeight
                    width: parent.width
                }
            }

            TableViewColumn {
                width: Math.max(layoutPanelTreeView.width, root.implicitWidth)
                role: "item"
            }
        }
    }
}
