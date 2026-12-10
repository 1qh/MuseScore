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
#include "notationplaybackstub.h"
#include "audio/common/audiotypes.h"
#include "engraving/types/types.h"
#include "midi/miditypes.h"
#include "notation/notationtypes.h"
#include <tuple>
#include <vector>

using namespace mu;
using namespace mu::notation;
using namespace mu::engraving;
using namespace muse;
using namespace muse::async;

NotationPlaybackStub::NotationPlaybackStub()
{
}

void NotationPlaybackStub::init()
{
}

void NotationPlaybackStub::reload()
{
}

void NotationPlaybackStub::setSendEventsOnScoreChange(const InstrumentTrackId&, bool)
{
}

void NotationPlaybackStub::sendEventsForChangedTracks()
{
}

muse::async::Channel<InstrumentTrackIdSet> NotationPlaybackStub::tracksDataChanged() const
{
    return {};
}

const engraving::InstrumentTrackId& NotationPlaybackStub::metronomeTrackId() const
{
    static const engraving::InstrumentTrackId dummy;
    return dummy;
}

engraving::InstrumentTrackId NotationPlaybackStub::chordSymbolsTrackId(const ID&) const
{
    return {};
}

bool NotationPlaybackStub::isChordSymbolsTrack(const engraving::InstrumentTrackId&) const
{
    return false;
}

const muse::mpe::PlaybackData& NotationPlaybackStub::trackPlaybackData(const engraving::InstrumentTrackId&) const
{
    static const muse::mpe::PlaybackData dummy;
    return dummy;
}

auto NotationPlaybackStub::activePlaybackPitches(
    [[maybe_unused]] muse::audio::secs_t position,
    [[maybe_unused]] const engraving::InstrumentTrackIdSet& includedTracks) const -> std::vector<muse::midi::note_idx_t>
{
    return {};
}

auto NotationPlaybackStub::playbackTrackLayers(
    [[maybe_unused]] const InstrumentTrackIdSet& includedTracks) const -> std::vector<InstrumentTrackIdSet>
{
    return {};
}

void NotationPlaybackStub::triggerEventsForItems(const std::vector<const EngravingItem*>&, muse::mpe::duration_t, bool)
{
}

void NotationPlaybackStub::triggerMetronome(muse::midi::tick_t)
{
}

void NotationPlaybackStub::triggerCountIn(muse::midi::tick_t, muse::secs_t&)
{
}

void NotationPlaybackStub::triggerControllers(const muse::mpe::ControllerChangeEventList&, notation::staff_idx_t, int)
{
}

InstrumentTrackIdSet NotationPlaybackStub::existingTrackIdSet() const
{
    return engraving::InstrumentTrackIdSet();
}

muse::async::Channel<InstrumentTrackId> NotationPlaybackStub::trackAdded() const
{
    return muse::async::Channel<InstrumentTrackId>();
}

muse::async::Channel<InstrumentTrackId> NotationPlaybackStub::trackRemoved() const
{
    return muse::async::Channel<InstrumentTrackId>();
}

auto NotationPlaybackStub::setExportCountIn(bool enabled) -> muse::secs_t
{
    return enabled ? -1 : 0;
}

muse::audio::secs_t NotationPlaybackStub::totalPlayTime() const
{
    return muse::audio::secs_t();
}

muse::async::Channel<muse::audio::secs_t> NotationPlaybackStub::totalPlayTimeChanged() const
{
    return muse::async::Channel<muse::audio::secs_t>();
}

auto NotationPlaybackStub::playedTickToSec([[maybe_unused]] muse::midi::tick_t tick) const -> muse::audio::secs_t
{
    return muse::audio::secs_t();
}

auto NotationPlaybackStub::secToPlayedTick([[maybe_unused]] muse::audio::secs_t sec) const -> muse::midi::tick_t
{
    return 0;
}

auto NotationPlaybackStub::secToTick([[maybe_unused]] muse::audio::secs_t sec) const -> muse::midi::tick_t
{
    return 0;
}

RetVal<muse::midi::tick_t> NotationPlaybackStub::playPositionTickByRawTick(muse::midi::tick_t) const
{
    return RetVal<muse::midi::tick_t>::make_ok(0);
}

RetVal<muse::midi::tick_t> NotationPlaybackStub::playPositionTickByElement(const EngravingItem*) const
{
    return RetVal<muse::midi::tick_t>::make_ok(0);
}

void NotationPlaybackStub::addLoopBoundary([[maybe_unused]] LoopBoundaryType boundaryType, [[maybe_unused]] muse::midi::tick_t tick)
{
}

void NotationPlaybackStub::setLoopBoundariesEnabled(bool)
{
}

bool NotationPlaybackStub::isLoopEnabled() const
{
    return false;
}

const LoopBoundaries& NotationPlaybackStub::loopBoundaries() const
{
    static const LoopBoundaries dummy;
    return dummy;
}

Notification NotationPlaybackStub::loopBoundariesChanged() const
{
    return Notification();
}

auto NotationPlaybackStub::multipliedTempo([[maybe_unused]] muse::midi::tick_t tick) const -> const Tempo&
{
    static const Tempo dummy;
    return dummy;
}

auto NotationPlaybackStub::beat([[maybe_unused]] muse::midi::tick_t tick) const -> MeasureBeat
{
    return MeasureBeat();
}

auto NotationPlaybackStub::beatToRawTick(int measureIndex, int beatIndex) const -> muse::midi::tick_t
{
    static_cast<void>(std::tie(measureIndex, beatIndex));
    return 0;
}

double NotationPlaybackStub::tempoMultiplier() const
{
    return 0;
}

void NotationPlaybackStub::setTempoMultiplier(double)
{
}

void NotationPlaybackStub::addSoundFlags(const std::vector<StaffText*>&)
{
}

void NotationPlaybackStub::removeSoundFlags(const InstrumentTrackIdSet&)
{
}

bool NotationPlaybackStub::hasSoundFlags(const engraving::InstrumentTrackIdSet&)
{
    return false;
}
