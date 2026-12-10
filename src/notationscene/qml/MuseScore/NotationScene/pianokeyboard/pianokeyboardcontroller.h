/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2022 MuseScore Limited and others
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
#include <array>
#include "notation/inotation.h"
#include <vector>
#include "notation/notationtypes.h"
#include <optional>
#include "notation/inotationplayback.h"
#include "engraving/types/types.h"
#include <cstddef>
#include <unordered_map>
#include "async/asyncable.h"
#include "audio/common/audiotypes.h"

#include "modularity/ioc.h"
#include "context/iglobalcontext.h"
#include "notation/inotationconfiguration.h"

#include "pianokeyboardtypes.h"

namespace mu::notation {
class INotationConfiguration;
}

namespace mu::notation {
class PianoKeyboardController : public muse::Contextable, public muse::async::Asyncable
{
public:
    muse::GlobalInject<INotationConfiguration> notationConfiguration;

private:
    muse::ContextInject<context::IGlobalContext> context = { this };
    muse::ContextInject<playback::IPlaybackController> playbackController = { this };

public:
    PianoKeyboardController(const muse::modularity::ContextPtr& iocCtx);

    void init();
    void setPlaybackTrackingEnabled(bool enabled);

    std::optional<piano_key_t> pressedKey() const;
    void setPressedKey(std::optional<piano_key_t> key);
    void setHoveredKey(std::optional<piano_key_t> key);

    auto keyPlaybackLayer(piano_key_t key) const -> size_t;
    static constexpr auto livePlaybackLayer() -> size_t { return 1; }
    static constexpr auto staffPlaybackLayer(size_t staff) -> size_t { return staff + livePlaybackLayer() + 1; }
    static constexpr auto chordPlaybackLayer(size_t staffCount) -> size_t { return staffPlaybackLayer(staffCount); }
    void setExportPlaybackPosition(const INotationPlaybackPtr& playback, const engraving::InstrumentTrackIdSet& tracks,
                                   std::optional<muse::audio::secs_t> position);
    KeyState keyState(piano_key_t key) const;
    muse::async::Notification keyStatesChanged() const;

    bool isFromMidi() const;

private:
    INotationPtr currentNotation() const;

    void onNotationChanged();
    void onMasterNotationChanged();
    void updateNotesKeys(const std::vector<const Note*>& receivedNotes, bool fromMidi);

    void onPlaybackStatusChanged(muse::audio::PlaybackStatus status);
    void onPlaybackPositionChanged(muse::audio::secs_t position);
    void refreshPlaybackKeys();
    void updatePlaybackKeys(muse::audio::secs_t position, bool force = false);
    void updatePlaybackLayers(const INotationPlaybackPtr& playback, const std::vector<engraving::InstrumentTrackIdSet>& layers,
                              muse::audio::secs_t position);

    auto replacePlaybackKeys(const PianoKeyLayers& keys) -> bool;

    void sendNoteOn(piano_key_t key);
    void sendNoteOff(piano_key_t key);

    INotationPtr m_notation;

    std::optional<piano_key_t> m_pressedKey = std::nullopt;
    std::optional<piano_key_t> m_hoveredKey = std::nullopt;
    std::unordered_set<piano_key_t> m_keys;
    std::unordered_set<piano_key_t> m_otherNotesInChord;
    std::unordered_map<piano_key_t, size_t> m_selectionLayers;
    PianoKeyLayers m_playbackKeys {};
    static constexpr std::size_t MIDI_CHANNEL_COUNT = 16;
    std::array<std::array<bool, PIANO_KEY_COUNT>, MIDI_CHANNEL_COUNT> m_liveKeys {};

    bool m_isFromMidi = false;
    bool m_isInitialized = false;
    bool m_isPlaybackTrackingEnabled = false;
    bool m_isWaitingForCountIn = false;

    muse::audio::PlaybackStatus m_playbackStatus = muse::audio::PlaybackStatus::Stopped;
    std::optional<muse::audio::secs_t> m_lastPlaybackPosition;
    std::optional<muse::audio::secs_t> m_countInStartPosition;
    std::optional<std::vector<engraving::InstrumentTrackIdSet> > m_playbackTrackLayers;

    muse::async::Notification m_keyStatesChanged;
};
}
