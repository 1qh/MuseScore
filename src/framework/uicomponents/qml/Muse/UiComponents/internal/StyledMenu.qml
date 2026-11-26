/*
* SPDX-License-Identifier: GPL-3.0-only
* MuseScore-CLA-applies
*
* MuseScore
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
import QtQuick.Window

import Muse.Ui
import Muse.UiComponents

MenuView {
    id: root

    property string accessibleName: ""
    required property bool hasSiblingMenus
    property alias height: content.height
    readonly property bool isPlacedAbove: root.popupPosition === PopupPosition.Top
    readonly property bool isSubMenuOpen: Boolean(root.subMenuLoader) && root.subMenuLoader.isMenuOpened
    property MenuMetrics menuMetrics: null
    property Component menuMetricsComponent: Component {
        MenuMetrics {
        }
    }
    property alias model: filteredModel.rawModel
    property int preferredAlign: Qt.AlignRight // Left, HCenter, Right
    property var subMenuLoader: null
    property alias width: content.width

    signal handleMenuItem(string itemId)
    signal loaded
    signal openNextMenu
    signal openPrevMenu

    function closeSubMenu() {
        if (root.isSubMenuOpen) {
            root.subMenuLoader.close();
        }
    }
    function navigateWithSymbolRequested(symbol, requestingMenuModel) {
        // If this menu does not have the focus, pass on to the next open menu.
        if (!content.navigationSection.active) {
            if (root.isSubMenuOpen) {
                root.subMenuLoader.menu.navigateWithSymbolRequested(symbol, requestingMenuModel);
            }
            return;
        }

        // Find the currently active item (if any). The search will start from the item
        // following it and will wrap from the beginning once the last item is reached.
        let startingIndex = 0;
        for (let i = 0; i < listView.count; ++i) {
            let loader = listView.itemAtIndex(i);
            if (loader && !loader.isSeparator && loader.item && loader.item.navigation.active) {
                startingIndex = i + 1;
                break;
            }
        }

        // Find the first menu item that matches the given underlined symbol (letter).
        let firstMatchingIndex = -1;
        let isSingleMatch = true;
        for (let j = 0; j < listView.count; ++j) {
            let index = startingIndex + j;
            if (index >= listView.count) {
                index -= listView.count;
            }

            let item = Boolean(model.get) ? model.get(index).item : model[index];
            if (item && item.enabled && requestingMenuModel.menuItemMatchesSymbol(item, symbol)) {
                if (firstMatchingIndex === -1) {
                    firstMatchingIndex = index;
                } else {
                    isSingleMatch = false;
                    break;
                }
            }
        }

        // Highlight the first matching menu item. If it is the only match, click it.
        // Otheriwise do nothing and give the user a chance to navigate to the other matches.
        if (firstMatchingIndex !== -1) {
            let loader = listView.itemAtIndex(firstMatchingIndex);
            if (loader) {
                if (root.isSubMenuOpen && root.subMenuLoader.parent !== loader.item) {
                    root.subMenuLoader.close();
                }

                loader.item.navigation.requestActive();

                if (isSingleMatch) {
                    Qt.callLater(loader.item.clicked, null);
                }
            }
        }
    }
    function requestFocus() {
        if (root.isSearchable) {
            searchLoader.requestFocus();
            Qt.callLater(prv.scrollToCurrent);
            return;
        }
        var focused = prv.focusOnSelected();
        if (!focused) {
            prv.focusOnFirstEnabled();
        }
    }

    desiredHeight: {
        const anchorItemHeight = Boolean(root.anchorItem) ? root.anchorItem.height - padding * 2 : Screen.height;
        const searchHeight = root.isSearchable ? searchLoader.height : 0;
        return Math.min(listView.actualHeight + searchHeight, anchorItemHeight);
    }
    desiredWidth: root.menuMetrics?.itemWidth ?? 0

    contentItem: PopupContent {
        id: content

        property alias cascadeAlign: root.cascadeAlign
        property NavigationPanel navigationPanel: NavigationPanel {
            accessible.name: root.accessibleName
            direction: NavigationPanel.Vertical
            name: "StyledMenu"
            order: 1
            section: content.navigationSection

            onNavigationEvent: function (event) {
                switch (event.type) {
                case NavigationEvent.Right:
                    var selectedItem = prv.selectedItem();
                    if (!Boolean(selectedItem) || !selectedItem.hasSubMenu) {
                        if (root.hasSiblingMenus) {
                            root.close(true);
                            root.openNextMenu();
                        }
                        return;
                    }

                    //! NOTE Go to submenu if shown
                    selectedItem.openSubMenuRequested(false);

                    event.accepted = true;

                    break;
                case NavigationEvent.Left:
                    if (root.isSubMenuOpen) {
                        root.subMenuLoader.close();
                        event.accepted = true;
                        return;
                    }

                    //! NOTE Go to parent item
                    if (root.navigationParentControl) {
                        root.navigationParentControl.requestActive();
                    }

                    root.close();

                    if (root.hasSiblingMenus) {
                        root.openPrevMenu();
                    }
                    break;
                case NavigationEvent.Up:
                case NavigationEvent.Down:
                    if (root.isSubMenuOpen) {
                        root.subMenuLoader.close();
                    }

                    break;
                }
            }
        }

        animationEnabled: false //! NOTE disabled - because trouble with simultaneous opening of submenu
        closeOnEscape: false
        contentHeight: root.contentHeight
        contentWidth: root.contentWidth
        isOpened: root.isOpened
        margins: 0
        objectName: "Menu"
        padding: root.padding
        popupPosition: root.popupPosition
        showArrow: root.showArrow

        Component.onCompleted: {
            var menuLoaderComponent = Qt.createComponent("../StyledMenuLoader.qml");
            root.subMenuLoader = menuLoaderComponent.createObject(root.window);
            root.subMenuLoader.menuAnchorItem = root.anchorItem;
            root.subMenuLoader.hasSiblingMenus = root.hasSiblingMenus;

            root.subMenuLoader.handleMenuItem.connect(function (itemId) {
                root.handleMenuItem(itemId);
            });

            root.subMenuLoader.opened.connect(function (itemId) {
                root.closePolicies = PopupView.NoAutoClose;
            });

            root.subMenuLoader.closed.connect(function (force) {
                root.closePolicies = PopupView.CloseOnPressOutsideParent;

                if (force) {
                    root.close(true);
                    root.openNextMenu();
                }
            });

            shortcutOverrideModel.init();
        }
        Keys.onShortcutOverride: function (event) {
            if (event.key === Qt.Key_Enter || event.key === Qt.Key_Return || event.key === Qt.Key_Escape) {
                event.accepted = false;
                return;
            }

            if (root.isSubMenuOpen && shortcutOverrideModel.isShortcutOverrideAllowed(event.key, event.modifiers)) {
                event.accepted = true;
            } else {
                event.accepted = false;
            }
        }
        navigationSection.onNavigationEvent: function (event) {
            if (event.type === NavigationEvent.Escape) {
                if (root.isSubMenuOpen) {
                    root.subMenuLoader.close();
                } else {
                    root.close();
                }
            }
        }
        onCloseRequested: {
            root.close();
        }

        ShortcutOverrideModel {
            id: shortcutOverrideModel
        }
        Loader {
            id: searchLoader

            signal requestFocus

            active: root.isSearchable
            height: item ? item.implicitHeight : 0
            width: parent.width

            // If the window is placed above then the search goes underneath the list
            y: root.isPlacedAbove ? parent.height - searchLoader.height : 0

            sourceComponent: Column {
                bottomPadding: root.isPlacedAbove ? root.viewMargins : 0
                spacing: root.viewMargins
                topPadding: root.isPlacedAbove ? 0 : root.viewMargins
                width: parent.width

                SeparatorLine {
                    visible: root.isPlacedAbove
                    width: parent.width
                }
                SearchField {
                    id: searchField

                    property bool searchNeedsRefocus: false

                    inputField.activeFocusOnPress: true
                    navigation.panel: content.navigationPanel
                    navigation.row: 0

                    onAccepted: {
                        if (!root.isSearching) {
                            return;
                        }
                        var item = prv.firstPickable();
                        if (item) {
                            root.handleMenuItem(item.id);
                        }
                    }
                    onSearchTextChanged: {
                        if (root.isSubMenuOpen) {
                            // This is a failsafe - see onIsSubmenuOpenChanged...
                            return;
                        }
                        root.isSearching = searchField.searchText !== "";
                        filteredModel.setFilterText(searchField.searchText);
                    }

                    anchors {
                        left: parent.left
                        leftMargin: root.viewMargins
                        right: parent.right
                        rightMargin: root.viewMargins
                    }
                    Connections {
                        function onIsSubMenuOpenChanged() {
                            // The following prevents a crash when typing while a submenu is open
                            if (root.isSubMenuOpen) {
                                if (searchField.inputField.focus) {
                                    searchField.inputField.focus = false;
                                    searchField.searchNeedsRefocus = true;
                                }
                                return;
                            }
                            if (searchField.searchNeedsRefocus) {
                                searchField.inputField.focus = true;
                                searchField.searchNeedsRefocus = false;
                            }
                        }

                        target: root
                    }
                    Connections {
                        function onRequestFocus() {
                            searchField.navigation.requestActive();
                        }

                        target: searchLoader
                    }
                }
                SeparatorLine {
                    visible: !root.isPlacedAbove
                    width: parent.width
                }
            }
        }
        StyledListView {
            id: listView

            // Slight hack: Due to the fact that this has a dynamic delegate, the height
            // calculation occurs with an error (by default, the delegate height is taken
            // as the item height). Let's manually calculate the height...
            readonly property int actualHeight: {
                const model = listView.model;
                if (!Boolean(model)) {
                    return 0;
                }

                var separatorCount = 0;
                for (let i = 0; i < model.length; i++) {
                    let item = Boolean(model.get) ? model.get(i).item : model[i];
                    if (!Boolean(item.title)) {
                        separatorCount++;
                    }
                }

                var itemHeight = 0;
                for (var child in listView.contentItem.children) {
                    itemHeight = Math.max(itemHeight, listView.contentItem.children[child].height);
                }

                const totalItemsHeight = itemHeight * (model.length - separatorCount);
                const totalSeparatorsHeight = separatorCount * prv.separatorHeight;
                const totalMarginsHeight = listView.anchors.topMargin + listView.anchors.bottomMargin;

                return totalItemsHeight + totalSeparatorsHeight + totalMarginsHeight;
            }

            arrowControlsAvailable: !root.isSearching

            // TODO: If it's true that the dynamic delegate causes problems with height calculations, then
            // the following logic is also likely to be unreliable [C.M]
            interactive: contentHeight > root.height
            model: filteredModel.filteredModel
            scrollBarPolicy: root.isSearching ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded
            spacing: 0
            width: parent.width

            delegate: Loader {
                id: loader

                required property int index
                readonly property bool isSeparator: !(modelData?.title)
                required property var model
                readonly property var modelData: Boolean(root.model.get) ? model.item : model.modelData

                sourceComponent: isSeparator ? separatorComp : (modelData?.isSectionHeader ? sectionHeaderComp :
                                                                                             menuItemComp)

                Component {
                    id: menuItemComp

                    StyledMenuItem {
                        id: item

                        iconAndCheckMarkMode: root.menuMetrics?.iconAndCheckMarkMode || StyledMenuItem.None
                        menuAnchorItem: root.anchorItem
                        modelData: loader.modelData
                        navigation.panel: content.navigationPanel
                        navigation.row: root.isSearchable ? loader.index + 1 : loader.index
                        padding: root.padding
                        parentWindow: root.window
                        reserveSpaceForShortcutsOrSubmenuIndicator: Boolean(root.menuMetrics) ? (
                                                                                                    root.menuMetrics.hasItemsWithShortcut
                                                                                                    || root.menuMetrics.hasItemsWithSubmenu) :
                                                                                                false
                        subMenuShowed: root.isSubMenuOpen && root.subMenuLoader.parent === item
                        wideIcon: root.menuMetrics?.hasItemsWithWideIcon || false
                        width: root.menuMetrics?.itemWidth ?? 0

                        navigation.onActiveChanged: {
                            if (item.navigation.active) {
                                listView.positionViewAtIndex(loader.index, ListView.Contain);
                            }
                        }
                        onCloseSubMenuRequested: {
                            root.subMenuLoader.close();
                        }
                        onHandleMenuItem: function (itemId) {
                            // NOTE: reset view state
                            listView.update();

                            root.handleMenuItem(itemId);
                        }
                        onOpenSubMenuRequested: function (byHover) {
                            if (!hasSubMenu) {
                                if (byHover) {
                                    root.subMenuLoader.close();
                                }

                                return;
                            }

                            if (!byHover) {
                                if (subMenuShowed) {
                                    root.subMenuLoader.close();
                                    return;
                                }
                            }

                            root.subMenuLoader.parent = item;
                            root.subMenuLoader.open(subMenuItems);
                        }
                    }
                }
                Component {
                    id: sectionHeaderComp

                    // A section's title: large, bold and at full contrast, and never a choice
                    StyledTextLabel {
                        bottomPadding: 6
                        color: ui.theme.fontPrimaryColor
                        font: ui.theme.titleBoldFont
                        height: implicitHeight + 16
                        horizontalAlignment: Text.AlignLeft
                        leftPadding: 12
                        rightPadding: 12
                        text: loader.modelData?.title ?? ""
                        topPadding: 10
                        verticalAlignment: Text.AlignBottom
                        width: root.menuMetrics?.itemWidth ?? 0
                    }
                }
                Component {
                    id: separatorComp

                    Rectangle {
                        color: ui.theme.strokeColor
                        height: prv.separatorHeight
                        width: root.menuMetrics?.itemWidth ?? 0
                    }
                }
            }

            onModelChanged: {
                root.menuMetrics = root.menuMetricsComponent.createObject(root);
                root.menuMetrics.calculate(listView.model);
            }

            FilteredFlyoutModel {
                id: filteredModel

                rawModel: root.model
            }

            // It would be preferable to use a Column for this but, due to the height problems outlined
            // above, the automatic height calculations do not work as expected...
            anchors {
                bottom: {
                    if (!root.isSearchable) {
                        return parent.bottom;
                    }
                    return root.isPlacedAbove ? searchLoader.top : parent.bottom;
                }
                bottomMargin: root.viewMargins
                top: {
                    if (!root.isSearchable) {
                        return parent.top;
                    }
                    return root.isPlacedAbove ? parent.top : searchLoader.bottom;
                }
                topMargin: root.viewMargins
            }
            QtObject {
                id: prv

                readonly property int separatorHeight: 1

                // The first enabled item without a submenu, picked by Enter while searching
                function firstPickable() {
                    var items = listView.model;
                    for (var i = 0; i < (items ? items.length : 0); ++i) {
                        var item = items[i];
                        if (item && item.title && item.enabled !== false && !(item.subitems && item.subitems.length)
                                && item.id) {
                            return item;
                        }
                    }
                    return null;
                }
                function focusOnFirstEnabled() {
                    for (var i = 0; i < listView.count; ++i) {
                        var loader = listView.itemAtIndex(i);
                        if (loader && !loader.isSeparator && loader.item && loader.item.enabled) {
                            loader.item.navigation.requestActive();
                            return true;
                        }
                    }

                    return false;
                }
                function focusOnSelected() {
                    var item = selectedItem();
                    if (Boolean(item)) {
                        item.navigation.requestActive();
                        return true;
                    }

                    return false;
                }

                // An item marked scrollTo is the current choice: show it when the menu opens
                function scrollToCurrent() {
                    var items = listView.model;
                    for (var i = 0; i < (items ? items.length : 0); ++i) {
                        if (items[i] && items[i].scrollTo) {
                            listView.positionViewAtIndex(i, ListView.Center);
                            return;
                        }
                    }
                }
                function selectedItem() {
                    for (var i = 0; i < listView.count; ++i) {
                        var loader = listView.itemAtIndex(i);
                        if (loader && !loader.isSeparator && loader.item && loader.item.isSelected) {
                            return loader.item;
                        }
                    }

                    return null;
                }
            }
        }
    }

    onAboutToClose: function (closeEvent) {
        closeSubMenu();
    }
}
