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
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents
import MuseScore.NotationScene

import "internal"

Item {
    id: root

    readonly property bool isAllSelected: notesInChordModel.isAllSelected && elementsModel.isAllSelected
    readonly property bool isNoneSelected: notesInChordModel.isNoneSelected && elementsModel.isNoneSelected
    property int navigationOrderStart: 0
    property NavigationSection navigationSection: null

    implicitHeight: flickable.contentHeight + clearAllSelectAllRow.height + 12
    implicitWidth: Math.max(voicesSection.naturalWidth, notesInChordSection.visible ? notesInChordSection.naturalWidth : 0,
                            notationElementsSection.naturalWidth, clearAllbutton.implicitWidth
                            + selectAllButton.implicitWidth + clearAllSelectAllRow.spacing) + 24

    StyledFlickable {
        id: flickable

        contentHeight: contentColumn.implicitHeight
        contentWidth: Math.max(flickable.width, root.implicitWidth)
        width: root.width

        Component.onCompleted: {
            voicesModel.load();
            notesInChordModel.load();
            elementsModel.load();
        }

        anchors {
            bottom: clearAllSelectAllRow.top
            left: root.left
            top: root.top
        }
        Column {
            id: contentColumn

            readonly property real buttonHeight: 24

            spacing: 10

            anchors {
                left: parent.left
                leftMargin: 12
                right: parent.right
                rightMargin: 12
                top: parent.top
            }
            SelectionFilterSection {
                id: voicesSection

                sectionTitle: qsTrc("notation", "Voices")

                navigation {
                    direction: NavigationPanel.Horizontal
                    order: root.navigationOrderStart + 1
                    section: root.navigationSection
                }
                RowLayout {
                    id: voiceButtonsRow

                    spacing: voicesSection.spacing
                    width: parent.width

                    Repeater {
                        delegate: FlatButton {
                            required property int index
                            required property var model

                            Layout.fillWidth: true
                            Layout.preferredHeight: contentColumn.buttonHeight
                            accentButton: model.isSelected
                            navigation.column: index
                            navigation.panel: voicesSection.navigation
                            text: model.title

                            onClicked: {
                                model.isSelected = !model.isSelected;
                            }
                        }
                        model: VoicesSelectionFilterModel {
                            id: voicesModel
                        }
                    }
                }
            }
            SeparatorLine {
            }
            SelectionFilterSection {
                id: notesInChordSection

                sectionTitle: qsTrc("notation", "Chords")
                visible: notesInChordModel.enabled

                navigation {
                    direction: NavigationPanel.Vertical
                    order: root.navigationOrderStart + 2
                    section: root.navigationSection
                }
                ColumnLayout {
                    id: notesInChordButtonsColumn

                    spacing: 6
                    width: parent.width

                    Repeater {
                        delegate: FlatButton {
                            required property int index
                            required property var model

                            Layout.fillWidth: true
                            Layout.preferredHeight: contentColumn.buttonHeight
                            accentButton: model.isSelected
                            navigation.panel: notesInChordSection.navigation
                            navigation.row: index
                            text: model.title
                            visible: model.isAllowed

                            onClicked: {
                                model.isSelected = !model.isSelected;
                            }
                        }
                        model: NotesInChordSelectionFilterModel {
                            id: notesInChordModel
                        }
                    }
                    ToggleButton {
                        Layout.fillWidth: true
                        checked: notesInChordModel.includeSingleNotes
                        navigation.name: "SingleNotesToggle"
                        navigation.panel: notesInChordSection.navigation
                        navigation.row: 100
                        text: qsTrc("notation", "Include single notes")

                        onToggled: {
                            notesInChordModel.includeSingleNotes = !notesInChordModel.includeSingleNotes;
                        }
                    }
                }
            }
            SeparatorLine {
                visible: notesInChordModel.enabled
            }
            SelectionFilterSection {
                id: notationElementsSection

                sectionTitle: qsTrc("notation", "Notation elements")

                navigation {
                    direction: NavigationPanel.Vertical
                    order: root.navigationOrderStart + 3
                    section: root.navigationSection
                }
                Column {
                    id: elementsColumn

                    spacing: notationElementsSection.spacing
                    width: parent.width

                    Repeater {
                        delegate: CheckBox {
                            required property int index
                            required property var model

                            checked: model.isSelected
                            isIndeterminate: model.isIndeterminate
                            navigation.panel: notationElementsSection.navigation
                            navigation.row: index
                            text: model.title
                            width: elementsColumn.width

                            onClicked: {
                                model.isSelected = !checked;
                            }
                        }
                        model: ElementsSelectionFilterModel {
                            id: elementsModel
                        }
                    }
                }
            }
        }
    }
    Row {
        id: clearAllSelectAllRow

        readonly property real buttonHeight: 30
        readonly property real buttonWidth: (clearAllSelectAllRow.width / 2) - (clearAllSelectAllRow.spacing / 2)
        property NavigationPanel navigation: NavigationPanel {
            direction: NavigationPanel.Horizontal
            name: "ClearAllSelectAllRow"
            order: root.navigationOrderStart + 4
            section: root.navigationSection
        }

        spacing: 8
        topPadding: 12

        anchors {
            bottom: root.bottom
            left: root.left
            margins: 12
            right: root.right
        }
        FlatButton {
            id: clearAllbutton

            enabled: !root.isNoneSelected
            height: clearAllSelectAllRow.buttonHeight
            navigation.column: 0
            navigation.panel: clearAllSelectAllRow.navigation
            text: qsTrc("notation", "Clear all")
            width: clearAllSelectAllRow.buttonWidth

            onClicked: {
                //! NOTE: By design voicesModel is exempt from clear/select all
                notesInChordModel.clearAll();
                elementsModel.clearAll();
            }
        }
        FlatButton {
            id: selectAllButton

            enabled: !root.isAllSelected
            height: clearAllSelectAllRow.buttonHeight
            navigation.column: 1
            navigation.panel: clearAllSelectAllRow.navigation
            text: qsTrc("notation", "Select all")
            width: clearAllSelectAllRow.buttonWidth

            onClicked: {
                //! NOTE: By design voicesModel is exempt from clear/select all
                notesInChordModel.selectAll();
                elementsModel.selectAll();
            }
        }
    }
}
