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

#pragma once

#include "playback/iplaybackcontroller.h"
#include <QString>
#include <QObject>
#include <qqmlintegration.h>

#include <set>

#include "async/asyncable.h"
#include "actions/actionable.h"

#include "modularity/ioc.h"
#include "actions/iactionsdispatcher.h"
#include "dockwindow/idockwindowprovider.h"
#include "extensions/iextensionsprovider.h"
#include "context/iglobalcontext.h"
#include "notation/inotationconfiguration.h"
#include "notationscene/inotationsceneconfiguration.h"
#include "braille/ibrailleconfiguration.h"
#include "iappshellconfiguration.h"

namespace mu::appshell {
class IAppShellConfiguration;
}
namespace mu::braille {
class IBrailleConfiguration;
}
namespace mu::notation {
class INotationConfiguration;
}
namespace mu::notation {
class INotationSceneConfiguration;
}

namespace mu::appshell {
class NotationPageModel : public QObject, public muse::Contextable, public muse::async::Asyncable, public muse::actions::Actionable
{
    Q_OBJECT
    Q_PROPERTY(bool liteIsBraillePanelVisible READ isBraillePanelVisible NOTIFY isBraillePanelVisibleChanged FINAL)

    Q_PROPERTY(bool isNavigatorVisible READ isNavigatorVisible NOTIFY isNavigatorVisibleChanged)
    Q_PROPERTY(bool isBraillePanelVisible READ isBraillePanelVisible NOTIFY isBraillePanelVisibleChanged)
    Q_PROPERTY(QString playbackToolBarId READ playbackToolBarName CONSTANT FINAL)
    Q_PROPERTY(QString undoRedoToolBarId READ undoRedoToolBarName CONSTANT FINAL)
    Q_PROPERTY(QString noteInputBarId READ noteInputBarName CONSTANT FINAL)
    Q_PROPERTY(QString extensionsToolBarId READ extensionsToolBarName CONSTANT FINAL)
    Q_PROPERTY(QString palettesPanelId READ palettesPanelName CONSTANT FINAL)
    Q_PROPERTY(QString layoutPanelId READ layoutPanelName CONSTANT FINAL)
    Q_PROPERTY(QString inspectorPanelId READ inspectorPanelName CONSTANT FINAL)
    Q_PROPERTY(QString selectionFiltersPanelId READ selectionFiltersPanelName CONSTANT FINAL)
    Q_PROPERTY(QString undoHistoryPanelId READ undoHistoryPanelName CONSTANT FINAL)
    Q_PROPERTY(QString mixerPanelId READ mixerPanelName CONSTANT FINAL)
    Q_PROPERTY(QString pianoKeyboardPanelId READ pianoKeyboardPanelName CONSTANT FINAL)
    Q_PROPERTY(QString navigatorPanelId READ navigatorPanelName CONSTANT FINAL)
    Q_PROPERTY(QString timelinePanelId READ timelinePanelName CONSTANT FINAL)
    Q_PROPERTY(QString drumsetPanelId READ drumsetPanelName CONSTANT FINAL)
    Q_PROPERTY(QString percussionPanelId READ percussionPanelName CONSTANT FINAL)
    Q_PROPERTY(QString statusBarId READ statusBarName CONSTANT FINAL)

    QML_ELEMENT

    muse::GlobalInject<notation::INotationConfiguration> notationConfiguration;
    muse::GlobalInject<notation::INotationSceneConfiguration> notationSceneConfiguration;
    muse::GlobalInject<braille::IBrailleConfiguration> brailleConfiguration;
    muse::GlobalInject<IAppShellConfiguration> configuration;
    muse::ContextInject<muse::actions::IActionsDispatcher> dispatcher = { this };
    muse::ContextInject<muse::dock::IDockWindowProvider> dockWindowProvider = { this };
    muse::ContextInject<muse::extensions::IExtensionsProvider> extensionsProvider = { this };
    muse::ContextInject<context::IGlobalContext> globalContext = { this };
    muse::ContextInject<playback::IPlaybackController> playbackController = { this };

    std::set<const void*> m_readerViewScores;

public:
    explicit NotationPageModel(QObject* parent = nullptr);

    bool isNavigatorVisible() const;
    bool isBraillePanelVisible() const;

    Q_INVOKABLE void init();

    Q_INVOKABLE QString notationToolBarName() const;
    Q_INVOKABLE QString playbackToolBarName() const;
    Q_INVOKABLE QString undoRedoToolBarName() const;
    Q_INVOKABLE QString noteInputBarName() const;
    Q_INVOKABLE QString extensionsToolBarName() const;

    Q_INVOKABLE QString palettesPanelName() const;
    Q_INVOKABLE QString layoutPanelName() const;
    Q_INVOKABLE QString inspectorPanelName() const;
    Q_INVOKABLE QString selectionFiltersPanelName() const;
    Q_INVOKABLE QString undoHistoryPanelName() const;

    Q_INVOKABLE QString mixerPanelName() const;
    Q_INVOKABLE QString pianoKeyboardPanelName() const;
#ifdef Q_MOC_RUN
    Q_INVOKABLE static QString navigatorPanelName();
#else
    Q_INVOKABLE static auto navigatorPanelName() -> QString;
#endif
    Q_INVOKABLE QString timelinePanelName() const;
    Q_INVOKABLE QString drumsetPanelName() const;
    Q_INVOKABLE QString percussionPanelName() const;

    Q_INVOKABLE QString statusBarName() const;

signals:
    void isNavigatorVisibleChanged();
    void isBraillePanelVisibleChanged();

private:
    void onNotationChanged();

    void toggleDock(const QString& name);

    void scheduleUpdateDrumsetPanelVisibility();
    void doUpdateDrumsetPanelVisibility();

    void scheduleUpdatePercussionPanelVisibility();
    void doUpdatePercussionPanelVisibility();

    void scheduleUpdateExtensionsToolBarVisibility();
    void doUpdateExtensionsToolBarVisibility();

    bool m_inited = false;
    bool m_keyboardOpenedByPlayback = false;
    bool m_updateDrumsetPanelVisibilityScheduled = false;
    bool m_updatePercussionPanelVisibilityScheduled = false;
    bool m_updateExtensionsToolBarVisibilityScheduled = false;
};
}
