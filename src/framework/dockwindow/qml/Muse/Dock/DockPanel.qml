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
import QtQuick

import Muse.Dock

DockPanelView {
    id: root

    default property alias contentComponent : contentLoader.sourceComponent
    property bool fitFloatingContent: false
    readonly property Item loadedContent: contentLoader.item as Item
    required navigationSection

    function fitContent() {
        if (!fitFloatingContent || !floating || !visible || !loadedContent) {
            return;
        }
        const size = naturalContentSize;
        if (size.width > 0 && size.height > 0) {
            resize(Math.ceil(size.width), Math.ceil(size.height));
        }
    }

    sizingContent: loadedContent

    onFloatingChanged: Qt.callLater(root.fitContent)
    onNaturalContentSizeChanged: Qt.callLater(root.fitContent)
    onPanelShown: Qt.callLater(root.fitContent)

    Loader {
        id: contentLoader

        active: root.visible && root.inited

        onLoaded: Qt.callLater(root.fitContent)
    }
}
