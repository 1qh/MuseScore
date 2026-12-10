/*
* SPDX-License-Identifier: GPL-3.0-only
* MuseScore-Studio-CLA-applies
*
* MuseScore Studio
* Music Composition & Notation
*
* Copyright (C) 2025 MuseScore Limited and others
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

import Muse.UiComponents
import Muse.Ui
import MuseScore.Project

ExportSettingsPage {
    id: root

    property bool isFFmpegAvailable: Boolean(root.model) && root.model.isFFmpegAvailable

    isExportAvailable: root.isFFmpegAvailable

    Loader {
        sourceComponent: root.isFFmpegAvailable ? videoSettingsComp : ffmpegMissingComp
        width: parent.width
    }
    Component {
        id: ffmpegMissingComp

        Column {
            spacing: 12
            width: parent.width

            StyledTextLabel {
                horizontalAlignment: Text.AlignLeft
                text: qsTrc("project/export",
                            "To export to this file format, an FFmpeg installation is required. You can also configure this in Preferences > Video.")
                width: parent.width
                wrapMode: Text.WordWrap
            }
            FilePicker {
                buttonText: qsTrc("project/export", "Locate existing installation")
                buttonType: FlatButton.TextOnly
                dialogTitle: qsTrc("project/export", "Choose FFmpeg library folder")
                dir: root.model ? root.model.ffmpegDir : ""
                navigation: root.navigationPanel
                navigationRowOrderStart: root.navigationOrder
                path: root.model ? root.model.ffmpegDir : ""
                pickerType: FilePicker.PickerType.Directory
                showPathField: false
                width: parent.width

                onPathEdited: function (newPath) {
                    if (root.model) {
                        root.model.ffmpegDir = newPath;
                    }
                }
            }
        }
    }
    Component {
        id: videoSettingsComp

        Column {
            spacing: 12
            width: parent.width

            AudioSettings {
                id: audioSection

                model: root.model
                navigationOrderStart: root.navigationOrder
                navigationPanel: root.navigationPanel
                showBitRateControl: true
            }
            ExportOptionItem {
                id: videoResolutionLabel

                text: qsTrc("project/export", "Video resolution")

                StyledDropdown {
                    id: videoResolutionDropdown

                    Layout.preferredWidth: 126
                    currentIndex: root.model ? indexOfValue(root.model.videoResolution) : -1
                    enabled: root.model && !root.model.isPracticeVideo
                    model: root.model ? root.model.availableVideoResolutions().map(function (res) {
                        return {
                            text: res,
                            value: res
                        };
                    }) : []
                    navigation.accessible.name: videoResolutionLabel.text + " " + currentText
                    navigation.name: "VideoResolutionDropdown"
                    navigation.panel: root.navigationPanel
                    navigation.row: audioSection.navigationOrderEnd + 1

                    onActivated: function (index, value) {
                        root.model.videoResolution = value;
                    }
                }
            }
            RadioButtonGroup {
                model: root.model ? root.model.availableViewModes().map(function (obj) {
                    return {
                        text: obj.text,
                        value: obj.value
                    };
                }) : []
                orientation: ListView.Vertical
                spacing: 8
                width: parent.width

                delegate: RoundedRadioButton {
                    required property int index
                    required property var modelData

                    checked: root.model.viewMode === modelData.value
                    navigation.accessible.name: modelData.text
                    navigation.name: modelData.text
                    navigation.panel: root.navigationPanel
                    navigation.row: videoResolutionDropdown.navigation.row + 1 + index
                    text: modelData.text

                    onToggled: root.model.viewMode = modelData.value
                }
            }
            StyledTextLabel {
                horizontalAlignment: Text.AlignLeft
                text: qsTrc("project/export", "Each selected part will be exported as a separate video file.")
                width: parent.width
                wrapMode: Text.WordWrap
            }
        }
    }
}
