#ifndef MU_PLAYBACK_REMEMBEREDINPUTSLOT_H
#define MU_PLAYBACK_REMEMBEREDINPUTSLOT_H

#include "types/id.h"
#include "engraving/types/types.h"
#include <boost/range/algorithm/find.hpp>
#include <boost/range/algorithm/transform.hpp>
#include <iterator>
#include <string>
#include <vector>

#include "async/notifylist.h"
#include "engraving/dom/part.h"
#include "notation/inotationparts.h"
#include "notation/inotationplayback.h"

namespace mu::playback::detail {
inline auto rememberedInputSlot(const engraving::InstrumentTrackId& trackId,
                                const engraving::InstrumentTrackId& metronomeId, bool isChordSymbols,
                                const std::vector<muse::ID>& orderedPartIds) -> std::string
{
    if (trackId == metronomeId) {
        return "metronome";
    }
    if (isChordSymbols) {
        return "chords";
    }
    const auto part = boost::range::find(orderedPartIds, trackId.partId);
    return part == orderedPartIds.cend() ? std::string {} : "position/" + std::to_string(std::distance(orderedPartIds.cbegin(), part) + 1);
}

inline auto rememberedInputSlot(const engraving::InstrumentTrackId& trackId,
                                const notation::INotationPlayback& playback, const notation::INotationParts& parts) -> std::string
{
    std::vector<muse::ID> orderedPartIds;
    const muse::async::NotifyList<const engraving::Part*>& orderedParts = parts.partList();
    boost::range::transform(orderedParts, std::back_inserter(orderedPartIds),
                            [](const engraving::Part* part) -> muse::ID { return part->id(); });
    return rememberedInputSlot(trackId, playback.metronomeTrackId(), playback.isChordSymbolsTrack(trackId), orderedPartIds);
}
}

#endif
