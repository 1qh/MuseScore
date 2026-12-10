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
import QtQuick.Controls

import Muse.Ui
import Muse.UiComponents
import MuseScore.Palette

Item {
    id: root

    readonly property bool isSearchFieldFocused: searchField.activeFocus
    property bool isSearchOpened: false
    property alias navigation: navPanel
    property PaletteProvider paletteProvider: null
    property var popupAnchorItem: null
    property alias popupMaxHeight: addPalettesPopup.maxHeight
    readonly property string searchText: searchField.searchText

    signal addCustomPaletteRequested(var paletteName)
    signal applyCurrentPaletteElementRequested

    function endSearch() {
        isSearchOpened = false;
        Qt.callLater(addPalettesButton.forceActiveFocus);
        Qt.callLater(addPalettesButton.navigation.requestActive);
    }
    function startSearch() {
        isSearchOpened = true;
        Qt.callLater(searchField.forceActiveFocus);
        Qt.callLater(searchField.selectAll);
    }

    implicitHeight: childrenRect.height
    implicitWidth: isSearchOpened ? searchField.implicitWidth : addPalettesButton.implicitWidth
                                    + addPalettesButton.anchors.rightMargin + startSearchButton.implicitWidth

    NavigationPanel {
        id: navPanel

        enabled: root.enabled && root.visible
        name: "PalettesHeader"

        onActiveChanged: function (active) {
            if (active) {
                root.forceActiveFocus();
            }
        }
    }
    QtObject {
        id: prv

        property bool isPopupOpened: Boolean(openedPopup) && openedPopup.isOpened
        property var openedPopup: null

        function closeOpenedPopup() {
            if (isPopupOpened) {
                resetOpenedPopup();
            }
        }
        function openPopup(popup, model) {
            if (isPopupOpened) {
                if (openedPopup === popup) {
                    resetOpenedPopup();
                    return;
                }

                resetOpenedPopup();
            }

            if (Boolean(popup)) {
                openedPopup = popup;

                if (Boolean(model)) {
                    popup.model = model;
                }

                popup.open();
            }
        }
        function resetOpenedPopup() {
            openedPopup.close();
            openedPopup = null;
        }
    }
    FlatButton {
        id: addPalettesButton

        anchors.left: parent.left
        anchors.right: startSearchButton.left
        anchors.rightMargin: 8
        enabled: visible
        navigation.order: 1
        navigation.panel: navPanel
        objectName: "AddPalettesBtn"
        text: qsTrc("palette", "Add palettes")
        visible: !root.isSearchOpened

        onClicked: {
            prv.openPopup(addPalettesPopup, root.paletteProvider.availableExtraPalettesModel());
        }

        AddPalettesPopup {
            id: addPalettesPopup

            anchorItem: root.popupAnchorItem
            paletteProvider: root.paletteProvider
            popupAvailableWidth: root.width

            onAddCustomPaletteRequested: {
                prv.openPopup(createCustomPalettePopup);
            }
        }
        CreateCustomPalettePopup {
            id: createCustomPalettePopup

            anchorItem: root.popupAnchorItem
            popupAvailableWidth: root.width

            onAddCustomPaletteRequested: function (paletteName) {
                root.addCustomPaletteRequested(paletteName);
            }
        }
    }
    FlatButton {
        id: startSearchButton

        anchors.right: parent.right
        enabled: visible
        icon: IconCode.SEARCH
        navigation.order: 2
        navigation.panel: navPanel
        objectName: "SearchPalettesBtn"
        toolTipTitle: qsTrc("palette", "Search palettes")
        visible: !root.isSearchOpened

        onClicked: {
            prv.closeOpenedPopup();
            root.startSearch();
        }
    }
    SearchField {
        id: searchField

        clearTextButtonVisible: true
        navigation.order: 3
        navigation.panel: navPanel
        objectName: "SearchPalettesField"
        visible: root.isSearchOpened
        width: parent.width

        Keys.onEscapePressed: root.endSearch()
        navigation.onActiveChanged: {
            if (navigation.active) {
                searchField.forceActiveFocus();
            }
        }
        onAccepted: root.applyCurrentPaletteElementRequested()
        onTextCleared: {
            root.endSearch();
        }
    }
}
