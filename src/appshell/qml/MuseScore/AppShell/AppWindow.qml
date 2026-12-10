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
import Muse.Shortcuts
import Muse.Toast

import MuseScore.AppShell

ApplicationWindow {
    id: root

    // On macOS the window fills the screen the first time it shows in each launch, as the Window menu's Fill does;
    // this runs after the saved window size is restored, which it would otherwise override
    property bool filledOnLaunch: false
    default property alias windowContent: windowContentItem.data

    function showMinimizedWithSavePreviousState() {
        bridge.showMinimizedWithSavePreviousState();
    }

    bottomPadding: 0
    color: UiEngine.liteTheme.backgroundPrimaryColor
    height: 800
    leftPadding: 0
    minimumHeight: 500
    minimumWidth: 1050
    objectName: "ApplicationWindow"
    rightPadding: 0
    title: titleProvider.title

    // The app runs under the merged title bar: no automatic padding for the title bar's safe area
    topPadding: 0
    visible: false
    width: 1150

    Component.onCompleted: {
        UiEngine.liteRootItem = root.contentItem;
        titleProvider.load()
    }
    onVisibleChanged: {
        if (visible && !filledOnLaunch && UiEngine.liteIsMacOS) {
            filledOnLaunch = true;
            Qt.callLater(bridge.fillScreen);
        }
    }

    MainWindowTitleProvider {
        id: titleProvider
    }
    MainWindowBridge {
        id: bridge

        fileModified: titleProvider.fileModified

        //! NOTE These properties of QWindow (of which ApplicationWindow is derived)
        //!      are not available in QML, so we access them via MainWindowBridge
        filePath: titleProvider.filePath
        window: root
    }
    GraphicsTestObject {
    }
    ToolTipProvider {
    }

    //! NOTE Need only create
    Shortcuts { }

    Item {
        id: windowContentItem
        anchors.fill: parent
    }
    ToastProvider {
        id: toastProvider

        navigationOrder: 100000
    }
}
