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
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import MuseScore.NotationScene

Item {
    id: root

    property int navigationOrderStart: 0
    property var navigationSection: null

    implicitHeight: listView.count * rowSize.implicitHeight + Math.max(0, listView.count - 1) * listView.spacing
    implicitWidth: measurementColumn.implicitWidth

    ListItemBlank {
        id: rowSize

        visible: false
    }
    Column {
        id: measurementColumn

        visible: false

        Repeater {
            model: undoHistoryModel

            delegate: Item {
                id: measurement

                required property int index
                required property string text

                height: rowSize.implicitHeight
                width: measuredText.implicitWidth + 12 + 16 + 6 + 12

                StyledTextLabel {
                    id: measuredText

                    font: measurement.index === undoHistoryModel.currentIndex ? ui.theme.bodyBoldFont : measurement.index
                                                                                > undoHistoryModel.currentIndex ? Qt.font(
                                                                                                                      Object.assign(
                                                                                                                          {}, ui.theme.bodyFont,
                                                                                                                          {
                                                                                                                              italic: true
                                                                                                                          })) : ui.theme.bodyFont
                    text: measurement.text
                }
            }
        }
    }
    StyledListView {
        id: listView

        anchors.fill: parent
        contentWidth: Math.max(width, root.implicitWidth)
        currentIndex: undoHistoryModel.currentIndex
        navigation.order: root.navigationOrderStart
        navigation.section: root.navigationSection
        objectName: "Undo/redo history"

        delegate: ListItemBlank {
            id: listItem

            required property int index
            readonly property bool isRedoable: index > undoHistoryModel.currentIndex
            required property string text

            isSelected: ListView.isCurrentItem
            navigation.accessible.name: text
            navigation.accessible.row: index
            navigation.order: index
            navigation.panel: listView.navigation
            width: listView.contentWidth

            onClicked: {
                undoHistoryModel.undoRedoToIndex(index);
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 6

                Item {
                    implicitHeight: checkMark.implicitHeight
                    implicitWidth: 16

                    StyledIconLabel {
                        id: checkMark

                        anchors.centerIn: parent
                        iconCode: IconCode.TICK_RIGHT_ANGLE
                        visible: listItem.ListView.isCurrentItem
                    }
                }
                StyledTextLabel {
                    Layout.fillWidth: true
                    font: {
                        if (listItem.ListView.isCurrentItem) {
                            return ui.theme.bodyBoldFont;
                        }

                        if (listItem.isRedoable) {
                            return Qt.font(Object.assign({}, ui.theme.bodyFont, {
                                                             italic: true
                                                         }));
                        }

                        return ui.theme.bodyFont;
                    }
                    horizontalAlignment: Text.AlignLeft
                    opacity: listItem.isRedoable ? 0.7 : 1
                    text: listItem.text
                }
            }
        }
        model: UndoHistoryModel {
            id: undoHistoryModel
        }
    }
}
