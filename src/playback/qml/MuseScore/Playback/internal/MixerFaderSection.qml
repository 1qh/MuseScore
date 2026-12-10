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

MixerPanelSection {
    id: root

    Item {
        id: content

        property string accessibleName: (Boolean(root.needReadChannelName) ? channelItem.title + " " : "")
                                        + root.headerTitle
        required property MixerChannelItem channelItem

        height: childrenRect.height
        width: root.channelItemWidth

        VolumeSlider {
            anchors.horizontalCenter: parent.horizontalCenter
            navigation.accessible.name: content.accessibleName + " " + readableVolumeLevel
                navigation.panel: content.channelItem.panel
                navigation.row: root.navigationRowStart
            stepSize: 1.0
            volumeLevel: content.channelItem.volumeLevel

                navigation.onActiveChanged: {
                    if (navigation.active) {
                    root.navigateControlIndexChanged({
                                                         row: navigation.row,
                                                         column: navigation.column
                                                     });
                }
            }
            onDecreaseRequested: {
                content.channelItem.volumeLevel -= stepSize;
                }
                onIncreaseRequested: {
                    content.channelItem.volumeLevel += stepSize
                }
            onVolumeLevelMoved: function (level) {
                content.channelItem.volumeLevel = Math.round(level * 10) / 10;
            }
        }
    }
}
