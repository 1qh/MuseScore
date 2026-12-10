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

#include <QJsonValue>
#include <gtest/gtest.h>

#include "testing/testregistry.h"
#include <vector>
#include <QJsonDocument>

#include "audio/common/audiotypes.h"
#include "engraving/types/types.h"
#include "playback/internal/rememberedinputslot.h"
#include "playback/internal/audibleinstrumenttracks.h"
#include "project/audioinputparamsjson.h"
#include "global/containers.h"
#include "global/types/id.h"
#include "global/types/string.h"
#include <cstdint>
#include <string>
#include <QByteArray>
#include <QJsonObject>
#include <QString>

namespace mu::playback::detail {
struct InstrumentTrackSoloMuteState;
}

namespace {
using mu::engraving::InstrumentTrackId;
using mu::engraving::InstrumentTrackIdSet;
namespace detail = mu::playback::detail;
auto makeTrackId(std::uint64_t partId) -> InstrumentTrackId
{
    InstrumentTrackId result;
    result.partId = muse::ID(partId);
    result.instrumentId = u"instrument";
    return result;
}

auto makeTrackState(const InstrumentTrackId& trackId,
                    bool mute = false,
                    bool solo = false,
                    bool hasPlaybackTrack = true,
                    bool isMetronome = false,
                    bool isChordSymbols = false) -> detail::InstrumentTrackSoloMuteState
{
    detail::InstrumentTrackSoloMuteState result;
    result.instrumentTrackId = trackId;
    result.soloMuteState.mute = mute;
    result.soloMuteState.solo = solo;
    result.hasPlaybackTrack = hasPlaybackTrack;
    result.isMetronome = isMetronome;
    result.isChordSymbols = isChordSymbols;
    return result;
}

auto audibleTrackIds(
    const std::vector<detail::InstrumentTrackSoloMuteState>& trackStates,
    bool playChordSymbols = true,
    bool isRangePlaybackMode = false,
    const InstrumentTrackIdSet& allowedInstrumentTrackIds = {}) -> InstrumentTrackIdSet
{
    return detail::audibleInstrumentTrackIds(
        detail::resolveEffectiveTrackSoloMuteStates(trackStates,
                                                    playChordSymbols,
                                                    isRangePlaybackMode,
                                                    allowedInstrumentTrackIds));
}
}

namespace {
class UnmutedPlaybackTracksAreAudible final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId firstTrackId = makeTrackId(1);
        const InstrumentTrackId secondTrackId = makeTrackId(2);

        const InstrumentTrackIdSet result = audibleTrackIds({
                makeTrackState(firstTrackId),
                makeTrackState(secondTrackId),
            });

        EXPECT_EQ(result.size(), 2U);
        EXPECT_TRUE(muse::contains(result, firstTrackId));
        EXPECT_TRUE(muse::contains(result, secondTrackId));
    }
};
}

namespace {
class PersistentOrExcerptMuteMakesTrackInaudible final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId mutedTrackId = makeTrackId(1);
        const InstrumentTrackId audibleTrackId = makeTrackId(2);

        const InstrumentTrackIdSet result = audibleTrackIds({
                makeTrackState(mutedTrackId, true),
                makeTrackState(audibleTrackId),
            });

        EXPECT_FALSE(muse::contains(result, mutedTrackId));
        EXPECT_TRUE(muse::contains(result, audibleTrackId));
    }
};
}

namespace {
class SoloMakesNonSoloTracksInaudible final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId soloTrackId = makeTrackId(1);
        const InstrumentTrackId nonSoloTrackId = makeTrackId(2);

        const InstrumentTrackIdSet result = audibleTrackIds({
                makeTrackState(soloTrackId, false, true),
                makeTrackState(nonSoloTrackId),
            });

        EXPECT_TRUE(muse::contains(result, soloTrackId));
        EXPECT_FALSE(muse::contains(result, nonSoloTrackId));
    }
};
}

namespace {
class DisabledChordSymbolsTrackIsInaudible final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId notationTrackId = makeTrackId(1);
        const InstrumentTrackId chordSymbolsTrackId = makeTrackId(2);
        const std::vector<detail::InstrumentTrackSoloMuteState> trackStates = {
            makeTrackState(notationTrackId),
            makeTrackState(chordSymbolsTrackId, false, false, true, false, true),
        };

        const InstrumentTrackIdSet disabledResult = audibleTrackIds(trackStates, false);
        const InstrumentTrackIdSet enabledResult = audibleTrackIds(trackStates, true);

        EXPECT_FALSE(muse::contains(disabledResult, chordSymbolsTrackId));
        EXPECT_TRUE(muse::contains(disabledResult, notationTrackId));
        EXPECT_TRUE(muse::contains(enabledResult, chordSymbolsTrackId));
    }
};
}

namespace {
class RangePlaybackOnlyAllowsSelectedTracks final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId selectedTrackId = makeTrackId(1);
        const InstrumentTrackId outsideRangeTrackId = makeTrackId(2);
        const InstrumentTrackIdSet allowedInstrumentTrackIds = { selectedTrackId };

        const InstrumentTrackIdSet result = audibleTrackIds({
                makeTrackState(selectedTrackId),
                makeTrackState(outsideRangeTrackId),
            }, true, true, allowedInstrumentTrackIds);

        EXPECT_TRUE(muse::contains(result, selectedTrackId));
        EXPECT_FALSE(muse::contains(result, outsideRangeTrackId));
    }
};
}

namespace {
class MetronomeIsExcludedAndDoesNotActivateSolo final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId notationTrackId = makeTrackId(1);
        const InstrumentTrackId metronomeTrackId = makeTrackId(2);

        const InstrumentTrackIdSet result = audibleTrackIds({
                makeTrackState(notationTrackId),
                makeTrackState(metronomeTrackId, false, true, true, true),
            });

        EXPECT_TRUE(muse::contains(result, notationTrackId));
        EXPECT_FALSE(muse::contains(result, metronomeTrackId));
    }
};
}

namespace {
class TrackWithoutPlaybackChannelIsInaudible final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId loadedTrackId = makeTrackId(1);
        const InstrumentTrackId unloadedTrackId = makeTrackId(2);

        const InstrumentTrackIdSet result = audibleTrackIds({
                makeTrackState(loadedTrackId),
                makeTrackState(unloadedTrackId, false, false, false),
            });

        EXPECT_TRUE(muse::contains(result, loadedTrackId));
        EXPECT_FALSE(muse::contains(result, unloadedTrackId));
    }
};
}

namespace {
class SoloTrackWithoutPlaybackChannelDoesNotMuteLoadedTracks final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId loadedTrackId = makeTrackId(1);
        const InstrumentTrackId unloadedSoloTrackId = makeTrackId(2);

        const InstrumentTrackIdSet result = audibleTrackIds({
                makeTrackState(loadedTrackId),
                makeTrackState(unloadedSoloTrackId, false, true, false),
            });

        EXPECT_TRUE(muse::contains(result, loadedTrackId));
        EXPECT_FALSE(muse::contains(result, unloadedSoloTrackId));
    }
};
}

namespace {
class RememberedInputSlotsFollowPartOrder final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId metronomeId = makeTrackId(99);
        const std::vector<muse::ID> orderedParts = { muse::ID(42), muse::ID(7) };
        EXPECT_EQ(detail::rememberedInputSlot(makeTrackId(42), metronomeId, false, orderedParts), "position/1");
        EXPECT_EQ(detail::rememberedInputSlot(makeTrackId(7), metronomeId, false, orderedParts), "position/2");
        constexpr std::uint64_t firstPartId = 42;
        InstrumentTrackId differentInstrument = makeTrackId(firstPartId);
        differentInstrument.instrumentId = u"flute";
        EXPECT_EQ(detail::rememberedInputSlot(differentInstrument, metronomeId, false, orderedParts), "position/1");
        const std::vector<muse::ID> reorderedParts = { muse::ID(7), muse::ID(42) };
        EXPECT_EQ(detail::rememberedInputSlot(makeTrackId(42), metronomeId, false, reorderedParts), "position/2");
        EXPECT_EQ(detail::rememberedInputSlot(makeTrackId(8), metronomeId, false, orderedParts), "");
    }
};
}

namespace {
class RememberedInputSlotsSeparateMetronomeAndChords final : public ::testing::Test
{
    void TestBody() override
    {
        const InstrumentTrackId metronomeId = makeTrackId(99);
        const std::vector<muse::ID> orderedParts = { muse::ID(42), muse::ID(7) };
        EXPECT_EQ(detail::rememberedInputSlot(metronomeId, metronomeId, false, orderedParts), "metronome");
        EXPECT_EQ(detail::rememberedInputSlot(makeTrackId(42), metronomeId, true, orderedParts), "chords");
        EXPECT_EQ(detail::rememberedInputSlot(makeTrackId(7), metronomeId, true, orderedParts), "chords");
    }
};
}

namespace {
class RememberedInputSlotJsonRoundTrip final : public ::testing::Test
{
    void TestBody() override
    {
        muse::audio::AudioInputParams pick;
        pick.resourceMeta.id = "reader.sf2";
        pick.resourceMeta.vendor = "Local";
        pick.resourceMeta.type = muse::audio::AudioResourceType::FluidSoundfont;
        pick.resourceMeta.hasNativeEditorSupport = true;
        pick.resourceMeta.attributes.emplace(u"preset", u"17");
        pick.configuration.emplace("state", std::string("a\0b", 3));
        const InstrumentTrackId metronomeId = makeTrackId(99);
        const std::vector<muse::ID> orderedParts = { muse::ID(42), muse::ID(7) };
        const QString slotName = QString::fromStdString(
            detail::rememberedInputSlot(makeTrackId(7), metronomeId, false, orderedParts));
        ASSERT_EQ(slotName, QString("position/2"));
        QJsonObject slotInputs;
        slotInputs.insert(slotName, mu::project::audioSettingsJson::inputParamsToJson(pick));
        const QByteArray json = QJsonDocument(slotInputs).toJson(QJsonDocument::Compact);
        const QJsonObject restoredSlots = QJsonDocument::fromJson(json).object();
        ASSERT_TRUE(restoredSlots.contains("position/2"));
        const QJsonObject slot = restoredSlots.value("position/2").toObject();
        checkSerializedSlot(slot);
        const auto restored = mu::project::audioSettingsJson::inputParamsFromJson(slot);
        checkRestoredResource(restored);
        if (::testing::Test::HasFatalFailure()) {
            return;
        }
        checkRestoredConfiguration(restored);
        if (::testing::Test::HasFatalFailure()) {
            return;
        }
        EXPECT_TRUE(restored == pick);
        EXPECT_FALSE(mu::project::audioSettingsJson::inputParamsFromJson(restoredSlots.value("position/3").toObject()).isValid());
    }

    static void checkSerializedSlot(const QJsonObject& slot)
    {
        EXPECT_EQ(slot.value("resourceMeta").toObject().value("type").toString(), QString("fluid_soundfont"));
        EXPECT_EQ(slot.value("unitConfiguration").toObject().value("state").toString(), QString("YQBi"));
    }

    static void checkRestoredResource(const muse::audio::AudioInputParams& restored)
    {
        ASSERT_TRUE(restored.isValid());
        EXPECT_EQ(restored.resourceMeta.id, "reader.sf2");
        EXPECT_EQ(restored.resourceMeta.vendor, "Local");
        EXPECT_EQ(restored.resourceMeta.type, muse::audio::AudioResourceType::FluidSoundfont);
        EXPECT_TRUE(restored.resourceMeta.hasNativeEditorSupport);
        EXPECT_EQ(restored.resourceMeta.attributeVal(u"preset"), muse::String(u"17"));
    }

    static void checkRestoredConfiguration(const muse::audio::AudioInputParams& restored)
    {
        ASSERT_EQ(restored.configuration.count("state"), 1U);
        EXPECT_EQ(restored.configuration.at("state"), std::string("a\0b", 3));
    }
};
}

void muse::testregistry::registerTests()
{
    ::testing::RegisterTest("PlaybackControllerTests", "UnmutedPlaybackTracksAreAudible", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<UnmutedPlaybackTracksAreAudible, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "PersistentOrExcerptMuteMakesTrackInaudible", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<PersistentOrExcerptMuteMakesTrackInaudible, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "SoloMakesNonSoloTracksInaudible", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<SoloMakesNonSoloTracksInaudible, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "DisabledChordSymbolsTrackIsInaudible", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<DisabledChordSymbolsTrackIsInaudible, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "RangePlaybackOnlyAllowsSelectedTracks", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<RangePlaybackOnlyAllowsSelectedTracks, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "MetronomeIsExcludedAndDoesNotActivateSolo", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<MetronomeIsExcludedAndDoesNotActivateSolo, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "TrackWithoutPlaybackChannelIsInaudible", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<TrackWithoutPlaybackChannelIsInaudible, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "SoloTrackWithoutPlaybackChannelDoesNotMuteLoadedTracks", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<SoloTrackWithoutPlaybackChannelDoesNotMuteLoadedTracks, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "RememberedInputSlotsFollowPartOrder", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<RememberedInputSlotsFollowPartOrder, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "RememberedInputSlotsSeparateMetronomeAndChords", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<RememberedInputSlotsSeparateMetronomeAndChords, ::testing::Test>);
    ::testing::RegisterTest("PlaybackControllerTests", "RememberedInputSlotJsonRoundTrip", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<RememberedInputSlotJsonRoundTrip, ::testing::Test>);
}
