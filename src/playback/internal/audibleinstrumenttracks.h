#ifndef MU_PLAYBACK_AUDIBLEINSTRUMENTTRACKS_H
#define MU_PLAYBACK_AUDIBLEINSTRUMENTTRACKS_H

#include "engraving/types/types.h"
#include <array>
#include <cstddef>
#include <vector>

#include "notation/inotationsolomutestate.h"
#include "global/containers.h"

namespace mu::playback::detail {
struct InstrumentTrackSoloMuteState {
    engraving::InstrumentTrackId instrumentTrackId;
    notation::INotationSoloMuteState::SoloMuteState soloMuteState;
    bool hasPlaybackTrack = false;
    bool isMetronome = false;
    bool isChordSymbols = false;
    std::array<std::byte, alignof(engraving::InstrumentTrackId) - sizeof(soloMuteState)
               - sizeof(hasPlaybackTrack) - sizeof(isMetronome) - sizeof(isChordSymbols)> alignment {};
};
struct EffectiveTrackSoloMuteState {
    engraving::InstrumentTrackId instrumentTrackId;
    notation::INotationSoloMuteState::SoloMuteState soloMuteState;
    bool forceMute = false;
    std::array<std::byte, alignof(engraving::InstrumentTrackId) - sizeof(soloMuteState) - sizeof(forceMute)> alignment {};
};

inline auto resolveEffectiveTrackSoloMuteStates(
    const std::vector<InstrumentTrackSoloMuteState>& trackStates, bool playChordSymbols, bool isRangePlaybackMode,
    const engraving::InstrumentTrackIdSet& allowedInstrumentTrackIds) -> std::vector<EffectiveTrackSoloMuteState>
{
    const bool hasSolo = muse::contains_if(trackStates, [](const auto& state) -> bool {
        return !state.isMetronome && state.hasPlaybackTrack && state.soloMuteState.solo;
    });
    std::vector<EffectiveTrackSoloMuteState> result;
    for (const auto& state : trackStates) {
        if (!state.hasPlaybackTrack || state.isMetronome) {
            continue;
        }
        bool shouldForceMute = hasSolo && !state.soloMuteState.solo;
        if (state.isChordSymbols && !shouldForceMute) {
            shouldForceMute = !playChordSymbols;
        }
        if (isRangePlaybackMode && !shouldForceMute) {
            shouldForceMute = !muse::contains(allowedInstrumentTrackIds, state.instrumentTrackId);
        }
        EffectiveTrackSoloMuteState effective;
        effective.instrumentTrackId = state.instrumentTrackId;
        effective.soloMuteState = state.soloMuteState;
        effective.forceMute = shouldForceMute;
        result.push_back(effective);
    }
    return result;
}

inline auto audibleInstrumentTrackIds(const std::vector<EffectiveTrackSoloMuteState>& trackStates) -> engraving::InstrumentTrackIdSet
{
    engraving::InstrumentTrackIdSet result;
    for (const auto& state : trackStates) {
        if (!state.soloMuteState.mute && !state.forceMute) {
            result.insert(state.instrumentTrackId);
        }
    }
    return result;
}
}

#endif
