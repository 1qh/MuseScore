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
            voicesModel.load()
            notesInChordModel.load()
            elementsModel.load()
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
                    section: root.navigationSection
                    order: root.navigationOrderStart + 1
                    direction: NavigationPanel.Horizontal
                }
                RowLayout {
                    id: voiceButtonsRow

                    spacing: voicesSection.spacing
                    width: parent.width

                    Repeater {
                        delegate: FlatButton {
                            id: voiceFilterButton

                            required property int index
                            required property bool isSelected
                            required property string title

                            Layout.fillWidth: true
                            Layout.preferredHeight: contentColumn.buttonHeight
                            accentButton: voiceFilterButton.isSelected
                            navigation.column: index
                            navigation.panel: voicesSection.navigation
                            text: voiceFilterButton.title

                            onClicked: {
                                voiceFilterButton.isSelected = !voiceFilterButton.isSelected;
                            }
                        }
                        model: VoicesSelectionFilterModel {
                            id: voicesModel
                        }
                    }
                }
            }

            SeparatorLine {}

            SelectionFilterSection {
                id: notesInChordSection

                sectionTitle: qsTrc("notation", "Chords")
                visible: notesInChordModel.enabled

                navigation {
                    section: root.navigationSection
                    order: root.navigationOrderStart + 2
                    direction: NavigationPanel.Vertical
                }
                ColumnLayout {
                    id: notesInChordButtonsColumn

                    spacing: 6
                    width: parent.width

                    Repeater {
                        delegate: FlatButton {
                            id: chordFilterButton

                            required property int index
                            required property bool isAllowed
                            required property bool isSelected
                            required property string title

                            Layout.fillWidth: true
                            Layout.preferredHeight: contentColumn.buttonHeight
                            accentButton: chordFilterButton.isSelected
                            navigation.panel: notesInChordSection.navigation
                            navigation.row: index
                            text: chordFilterButton.title
                            visible: chordFilterButton.isAllowed

                            onClicked: {
                                chordFilterButton.isSelected = !chordFilterButton.isSelected;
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
                        text: qsTranslate("notation", "Include single notes")

                        onToggled: {
                            notesInChordModel.includeSingleNotes = !notesInChordModel.includeSingleNotes
                        }
                    }
                }
            }

            SeparatorLine { visible: notesInChordModel.enabled }

            SelectionFilterSection {
                id: notationElementsSection

                sectionTitle: qsTrc("notation", "Notation elements")

                navigation {
                    section: root.navigationSection
                    order: root.navigationOrderStart + 3
                    direction: NavigationPanel.Vertical
                }
                Column {
                    id: elementsColumn

                    spacing: notationElementsSection.spacing
                    width: parent.width

                    Repeater {
                        delegateModelAccess: DelegateModel.ReadWrite

                        delegate: CheckBox {
                            id: elementFilterCheckBox

                            required property int index
                            required isIndeterminate
                            required property bool isSelected
                            required property string title

                            checked: elementFilterCheckBox.isSelected
                            navigation.panel: notationElementsSection.navigation
                            navigation.row: index
                            text: elementFilterCheckBox.title
                            width: elementsColumn.width

                            onClicked: {
                                elementFilterCheckBox.isSelected = !elementFilterCheckBox.checked;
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
            margins: 12
            bottom: root.bottom
            left: root.left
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
                notesInChordModel.clearAll()
                elementsModel.clearAll()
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
                notesInChordModel.selectAll()
                elementsModel.selectAll()
            }
        }
    }
}
