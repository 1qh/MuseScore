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
import MuseScore.Palette

import "internal"

Item {
    id: root

    property alias contextMenuModel: contextMenuModel
    property int navigationOrderStart: 1
    property NavigationSection navigationSection: null
    readonly property PaletteProvider paletteProvider: paletteRootModel.paletteProvider

    function applyCurrentPaletteElement() {
        paletteTree.applyCurrentElement();
    }

    implicitHeight: palettesPanelHeader.implicitHeight + contentColumn.spacing + (searchHint.visible
                                                                                  ? searchHint.implicitHeight :
                                                                                    notFoundHint.visible
                                                                                    ? notFoundHint.implicitHeight :
                                                                                      paletteTree.contentHeight)
    implicitWidth: Math.max(paletteTree.implicitWidth, palettesPanelHeader.implicitWidth + 2 * contentColumn.sideMargin)

    Component.onCompleted: {
        contextMenuModel.load();
    }

    PalettesPanelContextMenuModel {
        id: contextMenuModel

        onExpandCollapseAllRequested: function (expand) {
            paletteTree.expandCollapseAll(expand);
        }
    }
    PaletteRootModel {
        id: paletteRootModel

        onApplyCurrentPaletteElementRequested: {
            root.applyCurrentPaletteElement();
        }
        onPaletteSearchRequested: {
            palettesPanelHeader.startSearch();
        }
    }
    ColumnLayout {
        id: contentColumn

        readonly property int sideMargin: 12

        anchors.fill: parent
        anchors.leftMargin: sideMargin
        anchors.rightMargin: sideMargin
        spacing: sideMargin

        PalettesPanelHeader {
            id: palettesPanelHeader

            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            navigation.order: root.navigationOrderStart
            navigation.section: root.navigationSection
            paletteProvider: root.paletteProvider
            popupAnchorItem: root
            popupMaxHeight: contentColumn.height - palettesPanelHeader.height

            onAddCustomPaletteRequested: function (paletteName) {
                paletteTree.insertCustomPalette(0, paletteName);
            }
            onApplyCurrentPaletteElementRequested: {
                root.applyCurrentPaletteElement();
            }
        }
        StyledTextLabel {
            id: searchHint

            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            text: qsTrc("palette", "Start typing to search all palettes")
            verticalAlignment: Qt.AlignTop
            visible: palettesPanelHeader.isSearchOpened && !Boolean(palettesPanelHeader.searchText)
            wrapMode: Text.WordWrap
        }
        StyledTextLabel {
            id: notFoundHint

            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            text: qsTrc("global", "No results found")
            verticalAlignment: Qt.AlignTop
            visible: !searchHint.visible && !paletteTree.isResultFound
            wrapMode: Text.WordWrap
        }
        PaletteTree {
            id: paletteTree

            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.leftMargin: -contentColumn.sideMargin
            Layout.rightMargin: -contentColumn.sideMargin
            clip: true
            enableAnimations: !palettesPanelHeader.isSearchFieldFocused
            filter: palettesPanelHeader.searchText
            navigation.order: palettesPanelHeader.navigation.order + 1
            navigation.section: root.navigationSection
            paletteProvider: root.paletteProvider
            searchOpened: palettesPanelHeader.isSearchOpened
            visible: !searchHint.visible
        }
    }
}
