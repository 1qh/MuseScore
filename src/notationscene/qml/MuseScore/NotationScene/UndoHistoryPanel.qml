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
    property var navigationSection: null

    property int navigationOrderStart: 0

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

                    font: measurement.index === undoHistoryModel.currentIndex ? UiEngine.liteTheme.bodyBoldFont :
                                                                                measurement.index
                                                                                > undoHistoryModel.currentIndex ? Qt.font(
                                                                                                                      Object.assign(
                                                                                                                          {}, UiEngine.liteTheme.bodyFont,
                                                                                                                          {
                                                                                                                              italic: true
                                                                                                                          })) : UiEngine.liteTheme.bodyFont
                    text: measurement.text
                }
            }
        }
    }
    StyledListView {
        id: listView
        contentWidth: Math.max(width, root.implicitWidth)
        objectName: "Undo/redo history"

        anchors.fill: parent

        currentIndex: undoHistoryModel.currentIndex

        navigation.section: root.navigationSection
        navigation.order: root.navigationOrderStart

        model: UndoHistoryModel {
            id: undoHistoryModel
        }

        delegate: ListItemBlank {
            id: listItem

            required property string text
            required property int index

            readonly property bool isRedoable: index > undoHistoryModel.currentIndex

            isSelected: ListView.isCurrentItem

            navigation.panel: listView.navigation
            navigation.order: index
            navigation.accessible.name: text
            navigation.accessible.row: index
            width: listView.contentWidth

            onClicked: {
                undoHistoryModel.undoRedoToIndex(index)
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 6

                Item {
                    implicitWidth: 16
                    implicitHeight: checkMark.implicitHeight

                    StyledIconLabel {
                        id: checkMark

                        anchors.centerIn: parent
                        iconCode: IconCode.TICK_RIGHT_ANGLE
                        visible: listItem.ListView.isCurrentItem
                    }
                }
                StyledTextLabel {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignLeft
                    text: listItem.text
                    font: {
                        if (listItem.ListView.isCurrentItem) {
                            return UiEngine.liteTheme.bodyBoldFont;
                        }

                        if (listItem.isRedoable) {
                            return Qt.font(Object.assign({}, UiEngine.liteTheme.bodyFont, {
                                                             italic: true
                                                         }));
                        }

                        return UiEngine.liteTheme.bodyFont;
                    }
                    opacity: listItem.isRedoable ? 0.7 : 1
                }
            }
        }
    }
}
