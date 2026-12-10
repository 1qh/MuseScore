/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2024 MuseScore Limited and others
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
#ifndef MU_PLAYBACK_PLAYBACKCONTROLLERMOCK_H
#define MU_PLAYBACK_PLAYBACKCONTROLLERMOCK_H

#include "async/channel.h"
#include "gtest/gtest.h"
#include "engraving/types/types.h"
#include <gmock/gmock.h>

#include "playback/iplaybackcontroller.h"
#include "testing/methodmock.h"

namespace mu::playback {
class PlaybackControllerMock : public IPlaybackController
{
public:
    MOCK_METHOD(bool, isPlayAllowed, (), (const, override));
    MOCK_METHOD(muse::async::Notification, isPlayAllowedChanged, (), (const, override));

    MOCK_METHOD(bool, isPlaying, (), (const, override));
    MOCK_METHOD(muse::async::Notification, isPlayingChanged, (), (const, override));

    MOCK_METHOD(void, reset, (), (override));

    MOCK_METHOD((muse::async::Channel<muse::audio::secs_t, muse::midi::tick_t>), currentPlaybackPositionChanged, (), (const, override));

    MOCK_METHOD(muse::audio::TrackSequenceId, currentTrackSequenceId, (), (const, override));
    MOCK_METHOD(muse::async::Notification, currentTrackSequenceIdChanged, (), (const, override));

    MOCK_METHOD(const InstrumentTrackIdMap&, instrumentTrackIdMap, (), (const, override));
private:
    using MockSignature9 = engraving::InstrumentTrackIdSet();
    mutable muse::testregistry::MethodMock<MockSignature9> m_method9;
public:
    auto audibleInstrumentTrackIds() const -> engraving::InstrumentTrackIdSet override
    {
        return m_method9.invoke(this, "audibleInstrumentTrackIds");
    }

    auto gmock_audibleInstrumentTrackIds() const -> ::testing::MockSpec<MockSignature9>
    {
        return m_method9.expect(this);
    }

    auto gmock_audibleInstrumentTrackIds(const ::testing::internal::WithoutMatchers& withoutMatchers,
                                         ::testing::internal::Function<MockSignature9>* function) const -> ::testing::MockSpec<MockSignature9>
    {
        static_cast<void>(withoutMatchers);
        static_cast<void>(function);
        return m_method9.any(this);
    }

    MOCK_METHOD(muse::async::Channel<muse::audio::TrackId>, trackAdded, (), (const, override));
    MOCK_METHOD(muse::async::Channel<muse::audio::TrackId>, trackRemoved, (), (const, override));
private:
    using MockSignature12 = muse::async::Channel<bool>();
    mutable muse::testregistry::MethodMock<MockSignature12> m_method12;
public:
    auto playbackInitedChanged() const -> muse::async::Channel<bool> override
    {
        return m_method12.invoke(this, "playbackInitedChanged");
    }

    auto gmock_playbackInitedChanged() const -> ::testing::MockSpec<MockSignature12>
    {
        return m_method12.expect(this);
    }

    auto gmock_playbackInitedChanged(const ::testing::internal::WithoutMatchers& withoutMatchers,
                                     ::testing::internal::Function<MockSignature12>* function) const -> ::testing::MockSpec<MockSignature12>
    {
        static_cast<void>(withoutMatchers);
        static_cast<void>(function);
        return m_method12.any(this);
    }

    MOCK_METHOD(muse::async::Promise<muse::audio::SoundPresetList>, availableSoundPresets, (const engraving::InstrumentTrackId&), (const,
                                                                                                                                   override));

    MOCK_METHOD(const SoloMuteState&, trackSoloMuteState, (const engraving::InstrumentTrackId&),
                (const, override));
    MOCK_METHOD(void, setTrackSoloMuteState, (const engraving::InstrumentTrackId&, const SoloMuteState&),
                (override));

    MOCK_METHOD(void, playElements, (const std::vector<const notation::EngravingItem*>&, const PlayParams&, bool), (override));
    MOCK_METHOD(void, playNotes, (const notation::NoteValList&, notation::staff_idx_t, const notation::Segment*, const PlayParams&),
                (override));
    MOCK_METHOD(void, playMetronome, (int), (override));

    MOCK_METHOD(void, triggerControllers, (const muse::mpe::ControllerChangeEventList&, notation::staff_idx_t, int), (override));

    MOCK_METHOD(void, seekElement, (const notation::EngravingItem*, bool), (override));
    MOCK_METHOD(void, seekBeat, (int, int, bool), (override));

    MOCK_METHOD(bool, actionChecked, (const muse::actions::ActionCode&), (const, override));
    MOCK_METHOD(muse::async::Channel<muse::actions::ActionCode>, actionCheckedChanged, (), (const, override));

    MOCK_METHOD(muse::secs_t, totalPlayTime, (), (const, override));
    MOCK_METHOD(muse::async::Notification, totalPlayTimeChanged, (), (const, override));

    MOCK_METHOD(const notation::Tempo&, currentTempo, (), (const, override));
    MOCK_METHOD(muse::async::Notification, currentTempoChanged, (), (const, override));

    MOCK_METHOD(notation::MeasureBeat, currentBeat, (), (const, override));
    MOCK_METHOD(muse::audio::secs_t, beatToSecs, (int, int), (const, override));

    MOCK_METHOD(double, tempoMultiplier, (), (const, override));
    MOCK_METHOD(void, setTempoMultiplier, (double), (override));

    MOCK_METHOD(muse::Progress, loadingProgress, (), (const, override));

    MOCK_METHOD(void, applyProfile, (const SoundProfileName&), (override));

    MOCK_METHOD(void, setNotation, (notation::INotationPtr), (override));
    MOCK_METHOD(void, setIsExportingAudio, (bool), (override));
};
}

#endif // MU_PLAYBACK_PLAYBACKCONTROLLERMOCK_H
