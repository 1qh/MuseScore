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

#include "thirdparty/kors_modularity/modularity/context.h"
#include <QObject>
#include <qqmlintegration.h>

#include "async/asyncable.h"

#include "modularity/ioc.h"
#include "global/iinteractive.h"
#include "actions/iactionsdispatcher.h"
#include "context/iglobalcontext.h"
#include "iplaybackconfiguration.h"

#include "ui/qml/Muse/Ui/navigationpanel.h"

#include "audio/common/audiotypes.h"
#include "inputresourceitem.h"

namespace mu::playback {
class InputResourceItem;
}
namespace muse::ui {
class NavigationPanel;
}

namespace mu::playback {
class MixerChannelItem : public QObject, public muse::async::Asyncable, public muse::Contextable
{
    Q_OBJECT
    Q_PROPERTY(QString liteTitle READ title NOTIFY titleChanged FINAL)
    Q_PROPERTY(Type liteType READ type CONSTANT FINAL)
    Q_PROPERTY(bool liteForceMute READ forceMute NOTIFY forceMuteChanged FINAL)
    Q_PROPERTY(bool liteMuted READ muted WRITE setMuted NOTIFY mutedChanged FINAL)

    Q_PROPERTY(Type type READ type CONSTANT)
    Q_PROPERTY(bool outputOnly READ outputOnly CONSTANT)

    Q_PROPERTY(QString title READ title NOTIFY titleChanged)

    Q_PROPERTY(mu::playback::InputResourceItem * inputResourceItem READ inputResourceItem NOTIFY inputResourceItemChanged)

    Q_PROPERTY(float volumeLevel READ volumeLevel WRITE setVolumeLevel NOTIFY volumeLevelChanged)
    Q_PROPERTY(bool solo READ solo WRITE setSolo NOTIFY soloChanged)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY mutedChanged)
    Q_PROPERTY(bool forceMute READ forceMute NOTIFY forceMuteChanged)

    Q_PROPERTY(muse::ui::NavigationPanel * panel READ panel NOTIFY panelChanged)

    QML_ELEMENT;
    QML_UNCREATABLE("Must be created in C++ only")

    muse::GlobalInject<IPlaybackConfiguration> configuration;
    muse::ContextInject<muse::IInteractive> interactive = { this };
    muse::ContextInject<muse::actions::IActionsDispatcher> dispatcher = { this };
    muse::ContextInject<context::IGlobalContext> context = { this };

public:
    enum class Type {
        Unknown,
        PrimaryInstrument,
        SecondaryInstrument,
        Metronome,
        Master,
    };
    Q_ENUM(Type)

    MixerChannelItem()
        : muse::Contextable(muse::iocCtxForQmlObject(this)) {}
    MixerChannelItem(QObject* parent, Type type, bool outputOnly = false, muse::audio::TrackId trackId = -1);

    Type type() const;

    muse::audio::TrackId trackId() const;

    const engraving::InstrumentTrackId& instrumentTrackId() const;
    void setInstrumentTrackId(const engraving::InstrumentTrackId& instrumentTrackId);

    QString title() const;

    float volumeLevel() const;
    bool solo() const;
    bool muted() const;
    bool forceMute() const;

    muse::ui::NavigationPanel* panel() const;
    void setPanelOrder(int panelOrder);
    void setPanelSection(muse::ui::INavigationSection* section);

    void loadInputParams(const muse::audio::AudioInputParams& newParams);
    void loadOutputParams(const muse::audio::AudioOutputParams& newParams);
    void loadSoloMuteState(const notation::INotationSoloMuteState::SoloMuteState& newState);

    bool outputOnly() const;

    const muse::audio::AudioInputParams& inputParams() const;
    const muse::audio::AudioOutputParams& outputParams() const;

    InputResourceItem* inputResourceItem() const;

public slots:
    void setTitle(QString title);

    void setVolumeLevel(float volumeLevel);
    void setSolo(bool solo);
    void setMuted(bool mute);

signals:
    void titleChanged(QString title);

    void volumeLevelChanged(float volumeLevel);
    void soloChanged();
    void mutedChanged();
    void forceMuteChanged();

    void panelChanged(muse::ui::NavigationPanel* panel);

    void inputParamsChanged(const muse::audio::AudioInputParams& params);
    void outputParamsChanged(const muse::audio::AudioOutputParams& params);
    void soloMuteStateChanged(const notation::INotationSoloMuteState::SoloMuteState& state);

    void inputResourceItemChanged();

protected:
    notation::INotationPlaybackPtr notationPlayback() const;

    InputResourceItem* buildInputResourceItem();

    void openEditor(AbstractAudioResourceItem* item, const muse::actions::ActionQuery& action);
    void closeEditor(AbstractAudioResourceItem* item);

    bool askAboutChangingSound();

    Type m_type = Type::Unknown;

    muse::audio::TrackId m_trackId = -1;
    engraving::InstrumentTrackId m_instrumentTrackId;

    muse::audio::AudioInputParams m_inputParams;
    muse::audio::AudioOutputParams m_outParams;

    InputResourceItem* m_inputResourceItem = nullptr;

    QString m_title;
    bool m_outputOnly = false;

    muse::ui::NavigationPanel* m_panel = nullptr;
};
}
