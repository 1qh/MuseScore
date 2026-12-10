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
import QtQml.Models

import MuseScore.Palette
import Muse.Ui
import Muse.UiComponents

StyledListView {
    id: paletteTree

    property Item currentTreeItem: currentItem // most recently focused item at any level of the tree

    property bool enableAnimations: true
    property int expandDuration: enableAnimations ? 150 : 0 // duration of expand / collapse animations

    property var expandedPopupIndex:
        null // TODO: or use selection model? That would allow to preserve popups on removing palettes

    property string filter: ""
    property bool isResultFound: count !== 0

    // Scroll palettes list when dragging a palette close to the list's border
    property bool itemDragged: false
    property alias navigation: keynavTree
    property PaletteController paletteController: paletteProvider ? paletteProvider.mainPaletteController : null
    property AbstractItemModel paletteModel: Boolean(paletteProvider) ? paletteProvider.mainPaletteModel : null
    property PaletteProvider paletteProvider
    property bool searchOpened: false
    property string typeAheadStr: ''

    function applyCurrentElement() {
        var index = paletteSelectionModel.currentIndex;
        if (!index.valid && filter.length) {
            // in search and no cell selected: apply the first found element
            const parentIndex = paletteTreeDelegateModel.modelIndex(0);
            index = paletteModel.index(0, 0, parentIndex);
            paletteSelectionModel.select(index, ItemSelectionModel.Select);
        }

        paletteController.applyPaletteElement(index, Qt.NoModifier);
    }
    function canExpandAll() {
        return !paletteProvider.isSinglePalette && numberOfCollapsedPalettes() > 0;
    }
    function ensureYVisible(y) {
        if (y > footerItem.y) {
            footerItem.height = y - footerItem.y;
        }

        if (y > contentY + height) {
            contentY = y - height;
        } else if (y < contentY) {
            contentY = y;
        }
    }
    function expandCollapseAll(expand) {
        console.assert([true, false, null].indexOf(expand) !== -1, "Invalid value for expand: " + expand);
        // expand = true  - expand all
        //          false - collapse all
        //          null  - decide based on current state: expand if possible, collapse otherwise
        if (expand === null) {
            expand = canExpandAll();
        }

        for (let idx = 0; idx < count; idx++) {
            const paletteIndex = paletteModel.index(idx, 0);
            paletteModel.setData(paletteIndex, expand, PaletteTreeModel.PaletteExpandedRole);
        }

        currentItem.bringIntoViewAfterExpanding();

        return expand; // return true if we did expand
    }
    function focusNextMatchingItem(str, startIndex) {
        const modelIndex = paletteModel.index(startIndex, 0);
        const matchedIndexList = paletteModel.match(modelIndex, Qt.ToolTipRole, str);

        if (matchedIndexList.length) {
            currentIndex = matchedIndexList[0].row;
            currentItem.forceActiveFocus();
            positionViewAtIndex(currentIndex, ListView.Contain);
            return true;
        }

        return false;
    }
    function insertCustomPalette(idx, paletteName) {
        if (paletteTree.paletteController.insertNewItem(paletteTreeDelegateModel.rootIndex, idx, paletteName)) {
            positionViewAtIndex(idx, ListView.Contain);
        }
    }
    function numberOfCollapsedPalettes() {
        const startIndex = paletteModel.index(0, 0);
        const collapsedIndexList = paletteModel.match(startIndex, PaletteTreeModel.PaletteExpandedRole, false);
        return collapsedIndexList.length;
    }
    function numberOfExpandedPalettes() {
        const startIndex = paletteModel.index(0, 0);
        const collapsedIndexList = paletteModel.match(startIndex, PaletteTreeModel.PaletteExpandedRole, true);
        return collapsedIndexList.length;
    }
    function placeholderData() {
        return {
            display: "",
            gridSize: Qt.size(1, 1),
            drawGrid: false,
            custom: false,
            editable: false,
            expanded: false
        };
    }
    function removeSelectedItems(parentIndex) {
        PaletteUtils.removeSelectedItems(paletteController, paletteSelectionModel, parentIndex);
    }
    function typeAheadFind(chr) {
        if (typeAheadStr.length) {
            // continue search on current item
            const sameChr = chr === typeAheadStr;
            typeAheadStr += chr;
            const found = focusNextMatchingItem(typeAheadStr, currentIndex);

            if (found || !sameChr) {
                return;
            }
        }

        // start new search on next item
        typeAheadStr = chr;
        const nextIndex = (currentIndex === count - 1) ? 0 : currentIndex + 1;
        focusNextMatchingItem(chr, nextIndex);
    }

    cacheBuffer: 3000
    contentWidth: Math.max(width, implicitWidth)
    displayMarginBeginning: contentHeight
    displayMarginEnd: contentHeight
    highlightRangeMode: itemDragged ? ListView.ApplyRange : ListView.NoHighlightRange
    implicitWidth: {
        let result = 0;
        for (const child of contentItem.children) {
            if (child.naturalWidth !== undefined) {
                result = Math.max(result, child.naturalWidth);
            }
        }
        return result;
    }
    preferredHighlightBegin: Math.min(48, Math.floor(0.1 * height))
    preferredHighlightEnd: Math.ceil(height - preferredHighlightBegin)

    displaced: Transition {
        enabled: paletteTree.enableAnimations

        NumberAnimation {
            duration: 150
            property: "y"
        }
    }

    // placeholder footer item to reserve a space for "More" popup to expand
    footer: Item {
        height: 0
    }
    model: DelegateModel {
        id: paletteTreeDelegateModel

        model: paletteTree.paletteModel

        delegate: ItemDelegate {
            id: control

            property size cellSize: model.gridSize
            property bool drawGrid: model.drawGrid
            readonly property bool expanded: paletteTree.searchOpened || Boolean(model.expanded)
            required property int index
            required property var model
            property var modelIndex: paletteTree.model.modelIndex(index)
            readonly property real naturalWidth: Math.max(paletteHeader.implicitWidth, cellSize.width + 2
                                                          * mainPaletteContainer.padding) + leftPadding + rightPadding
            property int navigationRow: (index + 1) * 10000 // to make unique
            property bool popupExpanded: palettePopup.isOpened
            property int rowIndex: index
            property bool selected: paletteSelectionModel.hasSelection ? paletteSelectionModel.isSelected(modelIndex) :
                                                                         false

            function bringIntoViewAfterExpanding() {
                expandTimer.restart();
            }
            function finishDrag(dropAction) {
                paletteTree.itemDragged = false;

                if (dropAction !== Qt.IgnoreAction) {
                    paletteTree.currentIndex = -1;
                }

                const destIndex = placeholder.active ? placeholder.index : control.rowIndex;
                placeholder.removePlaceholder();
                const controller = paletteTree.paletteController;
                const root = paletteTreeDelegateModel.rootIndex;
                DelegateModel.inItems = true;
                DelegateModel.inPersistedItems = false;

                if (dropAction === Qt.MoveAction) {
                    controller.move(root, rowIndex, root, destIndex);
                }
            }
            function hidePalette() {
                paletteTree.expandedPopupIndex = null;
                paletteTree.paletteController.remove(modelIndex);
            }
            function toggleExpand() {
                model.expanded = !expanded;
            }
            function togglePopup(btn) {
                const expand = !popupExpanded;
                paletteTree.expandedPopupIndex = expand ? modelIndex : null;
                palettePopup.toggleOpened(model, control, btn);
            }

            Drag.active: paletteTree.paletteProvider.isPaletteDragEnabled && paletteHeaderDragArea.drag.active
            Drag.dragType: Drag.Automatic
            Drag.mimeData: {
                "application/musescore/palettetree": ""
            } // for keys filtering. TODO: make more reasonable MIME data?

            Drag.proposedAction: Qt.MoveAction
            Drag.supportedActions: Qt.MoveAction
            bottomPadding: expanded ? 4 : 0
            highlighted: (activeFocus && !selected) || DelegateModel.isUnresolved
            text: paletteTree.filter.length ? qsTrc("palette", "%1, contains %Ln matching element(s)", "",
                                                    mainPalette.count).arg(model.accessibleText) : model.expanded ? qsTrc(
                                                                                                                        "palette",
                                                                                                                        "%1 expanded",
                                                                                                                        "tree item not collapsed").arg(
                                                                                                                        model.accessibleText) :
                                                                                                                    model.accessibleText
            topPadding: 0
            width: paletteTree.contentWidth

            background: ListItemBlank {
                enabled: control.visible
                isSelected: control.selected
                navigation.accessible.name: control.text
                navigation.column: 0
                navigation.name: control.model.display
                navigation.panel: keynavTree
                navigation.row: control.navigationRow
                visible: !control.Drag.active

                navigation.onActiveChanged: {
                    if (navigation.active) {
                        forceActiveFocus();

                        if (!control.selected) {
                            paletteSelectionModel.setCurrentIndex(control.modelIndex, ItemSelectionModel.ClearAndSelect);
                        }

                        paletteTree.currentIndex = control.index;
                        paletteTree.positionViewAtIndex(control.rowIndex, ListView.Contain);
                    }
                }
                navigation.onTriggered: {
                    control.toggleExpand();
                }
            }
            contentItem: Column {
                state: control.Drag.active ? "dragged" : (control.expanded ? "expanded" : "collapsed")
                visible: !control.DelegateModel.isUnresolved

                states: [
                    State {
                        name: "collapsed"

                        PropertyChanges {
                            restoreEntryValues: false
                            target: mainPaletteContainer
                            visible: false
                        }
                    },
                    State {
                        name: "expanded"

                        PropertyChanges {
                            restoreEntryValues: false
                            target: mainPaletteContainer
                            visible: true
                        }
                    },
                    State {
                        name: "dragged"

                        PropertyChanges {
                            target: paletteHeader
                            text: ""
                            unresolved: true
                        }
                        PropertyChanges {
                            target: mainPaletteContainer
                            visible: false
                        }
                    }
                ]
                transitions: [
                    Transition {
                        enabled: paletteTree.enableAnimations
                        from: "collapsed"
                        to: "expanded"

                        NumberAnimation {
                            duration: paletteTree.expandDuration
                            easing.type: Easing.OutCubic
                            from: 0
                            property: "height"
                            target: mainPaletteContainer
                            to: mainPaletteContainer.implicitHeight
                        }
                    },
                    Transition {
                        enabled: paletteTree.enableAnimations
                        from: "expanded"
                        to: "collapsed"

                        SequentialAnimation {
                            PropertyAction {
                                property: "visible"
                                target: mainPaletteContainer
                                value: true
                            } // temporarily set palette visible to animate it being hidden
                            NumberAnimation {
                                duration: paletteTree.expandDuration
                                easing.type: Easing.OutCubic
                                from: mainPaletteContainer.implicitHeight
                                property: "height"
                                target: mainPaletteContainer
                                to: 0
                            }
                            PropertyAction {
                                property: "visible"
                                target: mainPaletteContainer
                                value: false
                            } // make palette invisible again
                            PropertyAction {
                                property: "height"
                                target: mainPaletteContainer
                                value: mainPaletteContainer.implicitHeight
                            } // restore the height binding
                        }
                    }
                ]

                TreePaletteHeader {
                    id: paletteHeader

                    custom: control.model.custom
                    editingEnabled: control.model.editable
                    expanded: control.expanded
                    hidePaletteElementVisible: {
                        return !control.selected && control.expanded && paletteSelectionModel.hasSelection
                                && paletteSelectionModel.columnIntersectsSelection(0, control.modelIndex)
                                && paletteTree.paletteModel.parent(paletteSelectionModel.currentIndex)
                                === control.modelIndex; // HACK to work around a (possible?) bug in columnIntersectsSelection
                    }
                    hovered: control.hovered
                    isInVisibleArea: control.y >= paletteTree.contentY && control.y < (paletteTree.contentY
                                                                                       + paletteTree.height)
                    modelIndex: control.modelIndex
                    navigationPanel: keynavTree
                    navigationRow: control.navigationRow
                    opacity: enabled ? 1 : ui.theme.itemOpacityDisabled
                    paletteProvider: paletteTree.paletteProvider
                    text: control.model.display
                    unresolved: control.DelegateModel.isUnresolved
                    width: parent.width

                    onEditPalettePropertiesRequested: {
                        const modelIndex = control.modelIndex;
                        paletteTree.paletteController.editPaletteProperties(modelIndex);
                    }
                    onEnableEditingToggled: function (val) {
                        control.model.editable = val;
                    }
                    onHidePaletteRequested: control.hidePalette()
                    onHideSelectedElementsRequested: paletteTree.removeSelectedItems(control.modelIndex)
                    onInsertNewPaletteRequested: paletteTree.insertCustomPalette(control.rowIndex, qsTrc("palette",
                                                                                                         "Untitled palette"))
                    onToggleExpandRequested: {
                        paletteTree.currentIndex = control.rowIndex;
                        control.toggleExpand();
                    }

                    MouseArea {
                        id: paletteHeaderDragArea

                        anchors.fill: parent
                        drag.axis: Drag.YAxis
                        drag.target: this // TODO or control or paletteHeader?

                        onClicked: function (mouse) {
                            control.clicked();
                        }
                        onDoubleClicked: function (mouse) {
                            control.doubleClicked();
                        }
                        onPressed: function (mouse) {
                            control.grabToImage(function (result) {
                                control.Drag.imageSource = result.url;
                                control.Drag.hotSpot.x = mouse.x;
                                control.Drag.hotSpot.y = mouse.y;
                            });
                        }
                    }
                }
                Rectangle {
                    id: mainPaletteContainer

                    readonly property int padding: 1

                    height: implicitHeight
                    implicitHeight: mainPalette.implicitHeight + 2 * padding
                    implicitWidth: parent.width

                    border {
                        color: ui.theme.strokeColor
                        width: 1
                    }
                    PaletteGridView {
                        id: mainPalette

                        anchors.fill: parent
                        anchors.margins: parent.padding
                        cellSize: control.cellSize
                        drawGrid: control.drawGrid
                        enableAnimations: paletteTree.enableAnimations
                        externalDropBlocked: paletteTree.expandedPopupIndex &&
                                             !control.popupExpanded // FIXME: find another way to prevent drops go under a popup

                        isInVisibleArea: {
                            var mainPaletteBottom = control.y + mainPalette.height;
                            return mainPaletteBottom >= paletteTree.contentY && mainPaletteBottom < (paletteTree.contentY
                                                                                                     + paletteTree.height);
                        }
                        navigationPanel: keynavTree
                        navigationRow: control.navigationRow + 1
                        paletteController: paletteTree.paletteController
                        paletteModel: control.DelegateModel.isUnresolved ? null : paletteTree.paletteModel
                        paletteRootIndex: control.modelIndex
                        selectionModel: paletteSelectionModel
                        showMoreButton: !paletteTree.searchOpened

                        onMoreButtonClicked: function (btn) {
                            control.togglePopup(btn);
                        }
                        onSetCurrentTreeItemRequested: function (item) {
                            paletteTree.currentTreeItem = item;
                        }
                        onVisibleChanged: {
                            if (!visible && control.popupExpanded) {
                                control.togglePopup();
                            }
                        }
                    }
                }
            }

            Component.onDestruction: {
                if (palettePopup.active && palettePopup.model === model) {
                    palettePopup.close();
                }
            }
            Drag.onDragFinished: function (dropAction) {
                Qt.callLater(finishDrag, dropAction);
            }
            Drag.onDragStarted: {
                if (popupExpanded) {
                    togglePopup();
                }

                paletteHeader.closeContextMenu();

                paletteTree.itemDragged = true;
                DelegateModel.inPersistedItems = true;
                DelegateModel.inItems = false;
                placeholder.makePlaceholder(control.rowIndex, paletteTree.placeholderData());
            }
            Keys.onShortcutOverride: function (event) {
                switch (event.key) {
                case Qt.Key_Backspace:
                case Qt.Key_Delete:
                    event.accepted = true;
                    paletteTree.removeSelectedItems();
                    break;
                default:
                    break;
                }
            }
            onActiveFocusChanged: {
                if (activeFocus) {
                    paletteTree.currentTreeItem = this;
                }
            }
            onClicked: {
                forceActiveFocus();

                if (paletteTree.paletteProvider.isSingleClickToOpenPalette) {
                    toggleExpand();

                    if (selected && !expanded) {
                        paletteSelectionModel.clearSelection();
                    } else if (!selected) {
                        paletteSelectionModel.setCurrentIndex(modelIndex, ItemSelectionModel.ClearAndSelect);
                    }
                } else {
                    const cmd = selected ? ItemSelectionModel.Toggle : ItemSelectionModel.ClearAndSelect;
                    paletteSelectionModel.setCurrentIndex(modelIndex, cmd);
                }

                paletteTree.currentIndex = index;
            }
            onDoubleClicked: {
                if (paletteTree.paletteProvider.isSingleClickToOpenPalette) {
                    return;
                }

                forceActiveFocus();
                paletteSelectionModel.setCurrentIndex(modelIndex, ItemSelectionModel.Deselect);
                toggleExpand();
            }
            onExpandedChanged: {
                if (ListView.isCurrentItem && !paletteTree.filter.length) {
                    bringIntoViewAfterExpanding();
                }
            }
            onPopupExpandedChanged: {
                paletteTree.interactive = !popupExpanded;
            }

            Timer {
                id: expandTimer

                interval: paletteTree.expandDuration + 50 // allow extra grace period

                onTriggered: paletteTree.positionViewAtIndex(control.index, ListView.Contain)
            }
            DropArea {
                anchors.fill: parent
                keys: ["application/musescore/palettetree"]

                onDropped: function (drop) {
                    if (drop.proposedAction === Qt.MoveAction)
                        drop.acceptProposedAction();
                }
                onEntered: {
                    const idx = control.DelegateModel.itemsIndex;

                    if (!control.DelegateModel.isUnresolved) {
                        placeholder.makePlaceholder(idx, paletteTree.placeholderData());
                        paletteTree.currentIndex = idx;
                    }
                }
            }
        }
    }

    onCurrentIndexChanged: {
        if (paletteSelectionModel.hasSelection && paletteSelectionModel.currentIndex.row !== currentIndex) {
            paletteSelectionModel.clearSelection();
        }
    }
    onExpandedPopupIndexChanged: {
        if (footerItem) {
            footerItem.height = 0;
        }
    }
    onFilterChanged: {
        if (Boolean(filter)) {
            paletteSelectionModel.clear();
            expandedPopupIndex = null;
        }

        if (paletteProvider) {
            paletteProvider.setFilter(filter);
            paletteTree.positionViewAtBeginning();   // Scroll to the top after a search
        }
    }
    onSearchOpenedChanged: {
        if (paletteProvider) {
            paletteProvider.setSearching(searchOpened);
        }
    }
    onTypeAheadStrChanged: {
        if (typeAheadStr.length) {
            typeAheadTimer.restart();
        }
    }

    NavigationPanel {
        id: keynavTree

        direction: NavigationPanel.Both
        enabled: paletteTree.enabled && paletteTree.visible
        name: "PalettesTree"

        onActiveChanged: function (active) {
            if (active) {
                paletteTree.forceActiveFocus();
            }
        }
    }
    ItemSelectionModel {
        id: paletteSelectionModel

        function selectRange(endIndex) {
            const firstRow = currentIndex.row;
            const lastRow = endIndex.row;
            const parentIndex = endIndex.parent;
            const step = firstRow < lastRow ? 1 : -1;
            const endRow = lastRow + step;
            for (var row = firstRow; row !== endRow; row += step) {
                const idx = paletteTree.paletteModel.index(row, 0, parentIndex);
                select(idx, ItemSelectionModel.Select);
            }
        }

        model: paletteTree.paletteModel
    }
    PlaceholderManager {
        id: placeholder

        delegateModel: paletteTreeDelegateModel
    }
    Timer {
        id: typeAheadTimer

        interval: 1000

        onTriggered: paletteTree.typeAheadStr = ''
    }
    Connections {
        function onIsSinglePaletteChanged() {
            if (paletteTree.paletteProvider.isSinglePalette) {
                // Collapse all except first one
                let hasFoundExpandedPalette = false;
                for (let idx = 0; idx < paletteTree.count; idx++) {
                    const paletteIndex = paletteTree.paletteModel.index(idx, 0);

                    if (hasFoundExpandedPalette) {
                        paletteTree.paletteModel.setData(paletteIndex, false, PaletteTreeModel.PaletteExpandedRole);
                        continue;
                    }

                    if (paletteTree.paletteModel.data(paletteIndex, PaletteTreeModel.PaletteExpandedRole)) {
                        hasFoundExpandedPalette = true;
                    }
                }
            }
        }

        target: paletteTree.paletteProvider
    }
    Loader {
        id: palettePopup

        property var control: null
        property alias isOpened: palettePopup.active
        property var model: null

        function close() {
            if (palettePopup.active) {
                (palettePopup.item as MoreElementsPopup).close();
            }
        }
        function toggleOpened(model, control, parent) {
            if (palettePopup.active) {
                palettePopup.close();
                return;
            }

            palettePopup.parent = parent;
            palettePopup.model = model;
            palettePopup.control = control;

            palettePopup.active = true;
            (palettePopup.item as MoreElementsPopup).setParentItem(parent);
            (palettePopup.item as MoreElementsPopup).toggleOpened();
        }

        active: false

        sourceComponent: MoreElementsPopup {
            id: moreElementsPopup

            property var control: palettePopup.control
            property var model: palettePopup.model
            property bool needScrollToBottom: false

            function scrollToPopupBottom() {
                //! FIXME Not worked as should
                //                        const popupBottom = implicitHeight + y + control.y + 14; // 14 for DropShadow in StyledPopup: depends on blur radius and vertical offset
                //                        paletteTree.ensureYVisible(popupBottom);
            }

            // TODO: change settings to "hidden" model?
            cellSize: control.cellSize
            drawGrid: control.drawGrid
            maxHeight: Math.min(0.75 * paletteTree.height, 500)
            paletteEditingEnabled: model.editable
            paletteIsCustom: model.custom
            paletteName: model.display

            onAddElementsRequested: function (mimeDataList) {
                const parentIndex = control.modelIndex;
                var idx = paletteTree.paletteModel.rowCount(parentIndex);

                for (var i = 0; i < mimeDataList.length; i++) {
                    const mimeData = mimeDataList[i];

                    if (paletteTree.paletteController.insert(parentIndex, idx, mimeData, Qt.MoveAction)) {
                        idx++;
                    }
                }
            }
            onClosed: {
                enablePaletteAnimations = false;
                // Deactivating the loader while dragging will cause a crash (#25848), so defer the deactivation...
                if (!moreElementsPopup.isDragInProgress) {
                    palettePopup.active = false;
                }
            }
            onContentHeightChanged: {
                if (isOpened && (needScrollToBottom || paletteTree.atYEnd))
                    scrollToPopupBottom();
            }
            onIsDragInProgressChanged: {
                const deactivationWasDeferred = !moreElementsPopup.isOpened && palettePopup.active;
                if (!moreElementsPopup.isDragInProgress && deactivationWasDeferred) {
                    // We're now safe to deactivate the loader...
                    palettePopup.active = false;
                }
            }
            onIsOpenedChanged: {
                // build pool model on first popup appearance
                if (isOpened && !poolPalette) {
                    poolPalette = paletteTree.paletteProvider.poolPaletteModel(control.modelIndex);
                    poolPaletteRootIndex = paletteTree.paletteProvider.poolPaletteIndex(control.modelIndex, poolPalette);
                    poolPaletteController = paletteTree.paletteProvider.poolPaletteController(poolPalette,
                                                                                              control.modelIndex);

                    customPalette = paletteTree.paletteProvider.customElementsPaletteModel;
                    customPaletteRootIndex = paletteTree.paletteProvider.customElementsPaletteIndex(
                                control.modelIndex); // TODO: make a property binding? (but that works incorrectly)
                    customPaletteController = paletteTree.paletteProvider.customElementsPaletteController;
                }
                if (!isOpened) {
                    paletteTree.expandedPopupIndex = null;
                }
            }
            onOpened: {
                scrollToPopupBottom();
                needScrollToBottom = false;
                enablePaletteAnimations = true;
            }
        }
    }
}
