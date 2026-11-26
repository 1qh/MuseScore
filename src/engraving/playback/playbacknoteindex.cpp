/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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

#include <utility>
#include "playbacknoteindex.h"

#include <boost/range/algorithm/sort.hpp>
#include <boost/range/algorithm/upper_bound.hpp>
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <limits>
#include <optional>
#include <variant>
#include <vector>

#include "midi/miditypes.h"
#include "mpe/events.h"
#include "mpe/mpetypes.h"

#include "realfn.h"

using namespace mu::engraving;
using namespace muse::mpe;

namespace {
constexpr timestamp_t MAX_TIMESTAMP = std::numeric_limits<timestamp_t>::max();
}

void PlaybackNoteIndex::clear()
{
    for (std::vector<Interval>& intervals : m_intervals) {
        intervals.clear();
    }
}

void PlaybackNoteIndex::add(const PlaybackEventsMap& events)
{
    for (const auto& [eventTimestamp, eventList] : events) {
        (void)eventTimestamp;

        for (const PlaybackEvent& event : eventList) {
            const muse::mpe::NoteEvent* noteEvent = std::get_if<muse::mpe::NoteEvent>(&event);
            if (noteEvent == nullptr) {
                continue;
            }

            const ArrangementContext& arrangement = noteEvent->arrangementCtx();
            if (arrangement.actualDuration <= 0) {
                continue;
            }

            const float pitchSteps = static_cast<float>(ZERO_PITCH_LEVEL_MIDI_EQUIVALENT)
                                     + (static_cast<float>(noteEvent->pitchCtx().nominalPitchLevel) / static_cast<float>(PITCH_LEVEL_STEP));
            //! NOTE: The keyboard cannot represent tuning offsets, so show the nearest equal-tempered key,
            //! matching MuseSampler's pitch carrier selection.
            const double roundedPitch = muse::RealRound(pitchSteps, 0);
            if (roundedPitch < 0.0 || roundedPitch >= static_cast<double>(PITCH_COUNT)) {
                continue;
            }
            const auto pitch = static_cast<std::size_t>(roundedPitch);

            const bool openEnded = arrangement.actualDuration == INFINITE_DURATION;
            timestamp_t end = MAX_TIMESTAMP;
            if (!openEnded && arrangement.actualTimestamp <= MAX_TIMESTAMP - arrangement.actualDuration) {
                //! NOTE: duration is positive here, so a negative timestamp can be added safely.
                //! Keep finite overflowing intervals saturated at MAX_TIMESTAMP.
                end = arrangement.actualTimestamp + arrangement.actualDuration;
            }

            if (!openEnded && end <= arrangement.actualTimestamp) {
                continue;
            }

            const auto intervalEnd = openEnded ? std::optional<timestamp_t> {} : std::optional<timestamp_t> { end };
            m_intervals.at(pitch).emplace_back(arrangement.actualTimestamp, intervalEnd);
        }
    }
}

void PlaybackNoteIndex::finalize()
{
    for (std::vector<Interval>& intervals : m_intervals) {
        if (intervals.empty()) {
            continue;
        }

        boost::range::sort(intervals, [](const Interval& left, const Interval& right) -> bool {
            return left.start < right.start || (left.start == right.start
                                                && left.end.value_or(MAX_TIMESTAMP) < right.end.value_or(MAX_TIMESTAMP));
        });

        std::size_t mergedSize = 1;
        for (std::size_t i = 1; i < intervals.size(); ++i) {
            Interval& merged = intervals.at(mergedSize - 1);
            const Interval& current = intervals.at(i);

            if (!merged.end.has_value() || current.start <= merged.end.value()) {
                if (merged.end.has_value() && current.end.has_value()) {
                    merged.end = std::max(merged.end.value(), current.end.value());
                } else {
                    merged.end.reset();
                }
                continue;
            }

            intervals.at(mergedSize++) = current;
        }

        intervals.resize(mergedSize);
    }
}

auto PlaybackNoteIndex::activePitches(timestamp_t timestamp) const -> std::vector<muse::midi::note_idx_t>
{
    std::vector<muse::midi::note_idx_t> result;

    for (std::size_t pitch = 0; pitch < m_intervals.size(); ++pitch) {
        const std::vector<Interval>& intervals = m_intervals.at(pitch);
        const auto upperBound = boost::range::upper_bound(intervals, timestamp,
                                                          [](timestamp_t value, const Interval& interval) -> bool {
            return value < interval.start;
        });

        if (upperBound == intervals.cbegin()) {
            continue;
        }

        const Interval& candidate = *std::prev(upperBound);
        if (!candidate.end.has_value() || timestamp < candidate.end.value()) {
            result.push_back(static_cast<muse::midi::note_idx_t>(pitch));
        }
    }

    return result;
}
