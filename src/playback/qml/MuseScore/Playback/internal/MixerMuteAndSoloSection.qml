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

import Muse.Ui
import Muse.UiComponents
import MuseScore.Playback

MixerPanelSection {
    id: root

    Item {
        id: content

        property string accessibleName: (Boolean(root.needReadChannelName) ? channelItem.title + " " : "")
                                        + root.headerTitle
        required property MixerChannelItem channelItem

        height: childrenRect.height
        width: root.channelItemWidth

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 6

            FlatToggleButton {
                id: muteButton

                checked: content.channelItem.muted

                // TODO: not use `enabled` for this, but present visually in some other way
                enabled: !(content.channelItem.muted && content.channelItem.forceMute)
                height: 20
                icon: IconCode.MUTE
                navigation.accessible.name: content.accessibleName + " " + qsTrc("playback", "Mute")
                navigation.name: "MuteButton"
                navigation.panel: content.channelItem.panel
                navigation.row: root.navigationRowStart
                width: 20

                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({
                                                             row: navigation.row,
                                                             column: navigation.column
                                                         });
                    }
                }
                onToggled: {
                    content.channelItem.muted = !checked;
                }
            }
            FlatToggleButton {
                id: soloButton

                checked: content.channelItem.solo
                enabled: !content.channelItem.muted || content.channelItem.forceMute
                height: 20
                icon: IconCode.SOLO
                navigation.accessible.name: content.accessibleName + " " + qsTrc("playback", "Solo")
                navigation.name: "SoloButton"
                navigation.panel: content.channelItem.panel
                navigation.row: root.navigationRowStart + 1
                visible: content.channelItem.type !== MixerChannelItem.Master && content.channelItem.type
                         !== MixerChannelItem.Metronome
                width: 20

                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({
                                                             row: navigation.row,
                                                             column: navigation.column
                                                         });
                    }
                }
                onToggled: {
                    content.channelItem.solo = !content.channelItem.solo;
                }
            }
        }
    }
}
