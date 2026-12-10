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

#include "thirdparty/kors_modularity/modularity/context.h"
#include "thirdparty/kors_modularity/modularity/modulesioc.h"
#include <unordered_set>
#include <string>
#include <QString>
#include "types/number.h"
#include "thirdparty/kors_async/async/notification.h"
#include "thirdparty/kors_async/async/channel.h"
#include "engraving/compat/dummyelement.h"
#include <gmock/gmock.h>
#include "testing/methodmock.h"
#include <gtest/gtest.h>
#include "testing/testregistry.h"
#include <cstddef>
#include "global/types/id.h"
#include "global/types/ret.h"
#include "global/types/retval.h"
#include "global/types/secs.h"
#include "global/types/string.h"
#include "project/inotationproject.h"
#include <memory>
#include <cstdint>
#include <utility>
#include <optional>
#include <vector>

#include "async/asyncable.h"
#include "async/channel.h"
#include "async/notification.h"
#include "audio/common/audiotypes.h"
#include "audio/main/iplayer.h"
#include "containers.h"
#include "context/iglobalcontext.h"
#include "context/iplaybackstate.h"
#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/note.h"
#include "engraving/types/types.h"
#include "midi/midievent.h"
#include "midi/miditypes.h"
#include "modularity/ioc.h"
#include "mpe/events.h"
#include "mpe/mpetypes.h"
#include "notation/iexcerptnotation.h"
#include "notation/imasternotation.h"
#include "notation/inotation.h"
#include "notation/inotationaccessibility.h"
#include "notation/inotationelements.h"
#include "notation/inotationinteraction.h"
#include "notation/inotationmidiinput.h"
#include "notation/inotationpainting.h"
#include "notation/inotationparts.h"
#include "notation/inotationplayback.h"
#include "notation/inotationsolomutestate.h"
#include "notation/inotationstyle.h"
#include "notation/inotationviewstate.h"
#include "notation/internal/inotationundostack.h"
#include "notation/notationtypes.h"
#include "notation/tests/mocks/notationconfigurationmock.h"
#include "notation/tests/mocks/notationinteractionmock.h"
#include "notation/tests/mocks/notationselectionmock.h"
#include "notationscene/qml/MuseScore/NotationScene/pianokeyboard/pianokeyboardtypes.h"
#include "playback/iplaybackcontroller.h"
#include "playback/tests/mocks/playbackcontrollermock.h"

#include "notationscene/qml/MuseScore/NotationScene/pianokeyboard/pianokeyboardcontroller.h"

namespace mu::engraving {
enum class LoopBoundaryType : signed char;
}

namespace mu::engraving {
class StaffText;
}

namespace mu::engraving {
class EngravingItem;
}

namespace {
using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;

using namespace muse;
using namespace mu;
using namespace mu::notation;

constexpr int MIDDLE_C_PITCH = 60;
constexpr int E4_PITCH = 64;
constexpr int F4_PITCH = 65;
constexpr int G4_PITCH = 67;
constexpr int A4_PITCH = 69;
constexpr int C5_PITCH = 72;
constexpr int LIVE_NOTE_VELOCITY = 80;
constexpr audio::TrackId CHANGED_PLAYBACK_TRACK_ID = 42;
constexpr modularity::IoCID FIRST_TEST_CONTEXT_ID = 100;

[[nodiscard]] auto makeSoloMuteState(bool mute, bool solo) -> INotationSoloMuteState::SoloMuteState
{
    INotationSoloMuteState::SoloMuteState result;
    result.mute = mute;
    result.solo = solo;
    return result;
}

class PlaybackStateFake : public context::IPlaybackState
{
public:
    auto playbackStatus() const -> audio::PlaybackStatus override
    {
        return m_state.first;
    }

    auto playbackStatusChanged() const -> async::Channel<audio::PlaybackStatus> override
    {
        return m_statusChanged;
    }

    auto playbackPosition() const -> audio::secs_t override
    {
        return m_state.second;
    }

    auto playbackPositionChanged() const -> async::Channel<audio::secs_t> override
    {
        return m_positionChanged;
    }

    void setStatus(audio::PlaybackStatus status)
    {
        m_state.first = status;
        m_statusChanged.send(status);
    }

    void setPosition(audio::secs_t position)
    {
        m_state.second = position;
        m_positionChanged.send(position);
    }

private:
    std::pair<audio::PlaybackStatus, audio::secs_t> m_state { audio::PlaybackStatus::Stopped, 0.0 };
    mutable async::Channel<audio::PlaybackStatus> m_statusChanged;
    mutable async::Channel<audio::secs_t> m_positionChanged;
};

class NotationMidiInputFake : public INotationMidiInput
{
public:
    void onMidiEventReceived(const muse::midi::Event& event) override
    {
        m_noteEventsReceived.send(event);
    }

    auto noteEventsReceived() const -> async::Channel<muse::midi::Event> override
    {
        return m_noteEventsReceived;
    }

    auto notesReceived() const -> async::Channel<std::vector<const engraving::Note*> > override
    {
        return m_notesReceived;
    }

    void onRealtimeAdvance() override
    {
    }

    void sendNotes(const std::vector<const engraving::Note*>& notes)
    {
        m_notesReceived.send(notes);
    }

private:
    mutable async::Channel<std::vector<const engraving::Note*> > m_notesReceived;
    mutable async::Channel<muse::midi::Event> m_noteEventsReceived;
};

class NotationSoloMuteStateFake : public INotationSoloMuteState
{
public:
    auto read([[maybe_unused]] const engraving::MscReader& reader, [[maybe_unused]] const io::path_t& prefix) -> Ret override
    {
        return {};
    }

    auto write([[maybe_unused]] io::IODevice* device) -> Ret override
    {
        return {};
    }

    [[nodiscard]] auto trackSoloMuteStateExists([[maybe_unused]] const engraving::InstrumentTrackId& trackId) const -> bool override
    {
        return false;
    }

    [[nodiscard]] auto trackSoloMuteState([[maybe_unused]] const engraving::InstrumentTrackId& trackId) const
    [[clang::lifetimebound]]->const SoloMuteState& override
    {
        return m_stateAndChanges.first;
    }

    void setTrackSoloMuteState(const engraving::InstrumentTrackId& trackId, const SoloMuteState& state) override
    {
        m_stateAndChanges.first = state;
        m_stateAndChanges.second.send(trackId, state);
    }

    void removeTrackSoloMuteState([[maybe_unused]] const engraving::InstrumentTrackId& trackId) override
    {
    }

    [[nodiscard]] auto trackSoloMuteStateChanged() const -> async::Channel<engraving::InstrumentTrackId, SoloMuteState> override
    {
        return m_stateAndChanges.second;
    }

private:
    std::pair<SoloMuteState, async::Channel<engraving::InstrumentTrackId, SoloMuteState> > m_stateAndChanges;
};

class NotationMock : public INotation
{
public:
private:
    using MockSignature0 = project::INotationProject * ();
    mutable muse::testregistry::MethodMock<MockSignature0> m_method0;
public:
    auto project() const -> project::INotationProject* override
    {
        return m_method0.invoke(this, "project");
    }

private:
    using MockSignature1 = IMasterNotationPtr();
    mutable muse::testregistry::MethodMock<MockSignature1> m_method1;
public:
    auto masterNotation() const -> IMasterNotationPtr override
    {
        return m_method1.invoke(this, "masterNotation");
    }

private:
    using MockSignature2 = QString();
    mutable muse::testregistry::MethodMock<MockSignature2> m_method2;
public:
    auto name() const -> QString override
    {
        return m_method2.invoke(this, "name");
    }

private:
    using MockSignature3 = QString();
    mutable muse::testregistry::MethodMock<MockSignature3> m_method3;
public:
    auto projectName() const -> QString override
    {
        return m_method3.invoke(this, "projectName");
    }

private:
    using MockSignature4 = QString();
    mutable muse::testregistry::MethodMock<MockSignature4> m_method4;
public:
    auto projectNameAndPartName() const -> QString override
    {
        return m_method4.invoke(this, "projectNameAndPartName");
    }

private:
    using MockSignature5 = QString();
    mutable muse::testregistry::MethodMock<MockSignature5> m_method5;
public:
    auto workTitle() const -> QString override
    {
        return m_method5.invoke(this, "workTitle");
    }

private:
    using MockSignature6 = QString();
    mutable muse::testregistry::MethodMock<MockSignature6> m_method6;
public:
    auto projectWorkTitle() const -> QString override
    {
        return m_method6.invoke(this, "projectWorkTitle");
    }

private:
    using MockSignature7 = QString();
    mutable muse::testregistry::MethodMock<MockSignature7> m_method7;
public:
    auto projectWorkTitleAndPartName() const -> QString override
    {
        return m_method7.invoke(this, "projectWorkTitleAndPartName");
    }

private:
    using MockSignature8 = bool ();
    mutable muse::testregistry::MethodMock<MockSignature8> m_method8;
public:
    auto isOpen() const -> bool override
    {
        return m_method8.invoke(this, "isOpen");
    }

private:
    using MockSignature9 = void (bool);
    mutable muse::testregistry::MethodMock<MockSignature9> m_method9;
    using MockArgument9_0 = muse::testregistry::MethodMock<MockSignature9>::Argument<0>;
public:
    auto setIsOpen(MockArgument9_0 argument0) -> void override
    {
        m_method9.invoke(this, "setIsOpen", std::forward<MockArgument9_0>(argument0));
    }

private:
    using MockSignature10 = async::Notification();
    mutable muse::testregistry::MethodMock<MockSignature10> m_method10;
public:
    auto openChanged() const -> async::Notification override
    {
        return m_method10.invoke(this, "openChanged");
    }

private:
    using MockSignature11 = bool ();
    mutable muse::testregistry::MethodMock<MockSignature11> m_method11;
public:
    auto hasVisibleParts() const -> bool override
    {
        return m_method11.invoke(this, "hasVisibleParts");
    }

private:
    using MockSignature12 = bool ();
    mutable muse::testregistry::MethodMock<MockSignature12> m_method12;
public:
    auto isMaster() const -> bool override
    {
        return m_method12.invoke(this, "isMaster");
    }

private:
    using MockSignature13 = ViewMode();
    mutable muse::testregistry::MethodMock<MockSignature13> m_method13;
public:
    auto viewMode() const -> ViewMode override
    {
        return m_method13.invoke(this, "viewMode");
    }

private:
    using MockSignature14 = void (const ViewMode&);
    mutable muse::testregistry::MethodMock<MockSignature14> m_method14;
    using MockArgument14_0 = muse::testregistry::MethodMock<MockSignature14>::Argument<0>;
public:
    auto setViewMode(MockArgument14_0 argument0) -> void override
    {
        m_method14.invoke(this, "setViewMode", std::forward<MockArgument14_0>(argument0));
    }

private:
    using MockSignature15 = async::Notification();
    mutable muse::testregistry::MethodMock<MockSignature15> m_method15;
public:
    auto viewModeChanged() const -> async::Notification override
    {
        return m_method15.invoke(this, "viewModeChanged");
    }

private:
    using MockSignature16 = INotationPaintingPtr();
    mutable muse::testregistry::MethodMock<MockSignature16> m_method16;
public:
    auto painting() const -> INotationPaintingPtr override
    {
        return m_method16.invoke(this, "painting");
    }

private:
    using MockSignature17 = INotationViewStatePtr();
    mutable muse::testregistry::MethodMock<MockSignature17> m_method17;
public:
    auto viewState() const -> INotationViewStatePtr override
    {
        return m_method17.invoke(this, "viewState");
    }

private:
    using MockSignature18 = INotationSoloMuteStatePtr();
    mutable muse::testregistry::MethodMock<MockSignature18> m_method18;
public:
    auto soloMuteState() const -> INotationSoloMuteStatePtr override
    {
        return m_method18.invoke(this, "soloMuteState");
    }

    auto gmock_soloMuteState() const -> ::testing::MockSpec<MockSignature18>
    {
        return m_method18.expect(this);
    }

private:
    using MockSignature19 = INotationInteractionPtr();
    mutable muse::testregistry::MethodMock<MockSignature19> m_method19;
public:
    auto interaction() const -> INotationInteractionPtr override
    {
        return m_method19.invoke(this, "interaction");
    }

    auto gmock_interaction() const -> ::testing::MockSpec<MockSignature19>
    {
        return m_method19.expect(this);
    }

private:
    using MockSignature20 = INotationMidiInputPtr();
    mutable muse::testregistry::MethodMock<MockSignature20> m_method20;
public:
    auto midiInput() const -> INotationMidiInputPtr override
    {
        return m_method20.invoke(this, "midiInput");
    }

    auto gmock_midiInput() const -> ::testing::MockSpec<MockSignature20>
    {
        return m_method20.expect(this);
    }

private:
    using MockSignature21 = INotationUndoStackPtr();
    mutable muse::testregistry::MethodMock<MockSignature21> m_method21;
public:
    auto undoStack() const -> INotationUndoStackPtr override
    {
        return m_method21.invoke(this, "undoStack");
    }

private:
    using MockSignature22 = INotationStylePtr();
    mutable muse::testregistry::MethodMock<MockSignature22> m_method22;
public:
    auto style() const -> INotationStylePtr override
    {
        return m_method22.invoke(this, "style");
    }

private:
    using MockSignature23 = INotationElementsPtr();
    mutable muse::testregistry::MethodMock<MockSignature23> m_method23;
public:
    auto elements() const -> INotationElementsPtr override
    {
        return m_method23.invoke(this, "elements");
    }

private:
    using MockSignature24 = INotationAccessibilityPtr();
    mutable muse::testregistry::MethodMock<MockSignature24> m_method24;
public:
    auto accessibility() const -> INotationAccessibilityPtr override
    {
        return m_method24.invoke(this, "accessibility");
    }

private:
    using MockSignature25 = INotationPartsPtr();
    mutable muse::testregistry::MethodMock<MockSignature25> m_method25;
public:
    auto parts() const -> INotationPartsPtr override
    {
        return m_method25.invoke(this, "parts");
    }

private:
    using MockSignature26 = async::Notification();
    mutable muse::testregistry::MethodMock<MockSignature26> m_method26;
public:
    auto notationChanged() const -> async::Notification override
    {
        return m_method26.invoke(this, "notationChanged");
    }
};

class GlobalContextFake : public context::IGlobalContext
{
public:
    void setCurrentProject(const project::INotationProjectPtr& project) override
    {
        m_project = project;
        m_projectChanged.notify();
    }

    auto currentProject() const -> project::INotationProjectPtr override
    {
        return m_project;
    }

    auto currentProjectChanged() const -> async::Notification override
    {
        return m_projectChanged;
    }

    auto currentMasterNotation() const -> IMasterNotationPtr override
    {
        return m_masterNotation;
    }

    auto currentMasterNotationChanged() const -> async::Notification override
    {
        return m_masterNotationChanged;
    }

    void setCurrentNotation(const INotationPtr& notation) override
    {
        m_notation = notation;
        m_notationChanged.notify();
    }

    auto currentNotation() const -> INotationPtr override
    {
        return m_notation;
    }

    auto currentNotationChanged() const -> async::Notification override
    {
        return m_notationChanged;
    }

    void setCurrentPlayer([[maybe_unused]] const audio::IPlayerPtr& player) override
    {
    }

    auto playbackState() const -> context::IPlaybackStatePtr override
    {
        return m_playbackState;
    }

    void setCurrentMasterNotation(const IMasterNotationPtr& notation)
    {
        m_masterNotation = notation;
        m_masterNotationChanged.notify();
    }

    void setPlaybackState(const context::IPlaybackStatePtr& state)
    {
        m_playbackState = state;
    }

private:
    project::INotationProjectPtr m_project;
    IMasterNotationPtr m_masterNotation;
    INotationPtr m_notation;
    context::IPlaybackStatePtr m_playbackState;
    mutable async::Notification m_projectChanged;
    mutable async::Notification m_masterNotationChanged;
    mutable async::Notification m_notationChanged;
};

class NotationPlaybackMock : public INotationPlayback
{
public:
private:
    using MockSignature27 = void ();
    mutable muse::testregistry::MethodMock<MockSignature27> m_method27;
public:
    auto init() -> void override
    {
        m_method27.invoke(this, "init");
    }

private:
    using MockSignature28 = void ();
    mutable muse::testregistry::MethodMock<MockSignature28> m_method28;
public:
    auto reload() -> void override
    {
        m_method28.invoke(this, "reload");
    }

private:
    using MockSignature29 = void (const engraving::InstrumentTrackId&, bool);
    mutable muse::testregistry::MethodMock<MockSignature29> m_method29;
    using MockArgument29_0 = muse::testregistry::MethodMock<MockSignature29>::Argument<0>;
    using MockArgument29_1 = muse::testregistry::MethodMock<MockSignature29>::Argument<1>;
public:
    auto setSendEventsOnScoreChange(MockArgument29_0 argument0, MockArgument29_1 argument1) -> void override
    {
        m_method29.invoke(this, "setSendEventsOnScoreChange", std::forward<MockArgument29_0>(argument0),
                          std::forward<MockArgument29_1>(argument1));
    }

private:
    using MockSignature30 = void ();
    mutable muse::testregistry::MethodMock<MockSignature30> m_method30;
public:
    auto sendEventsForChangedTracks() -> void override
    {
        m_method30.invoke(this, "sendEventsForChangedTracks");
    }

private:
    using MockSignature31 = async::Channel<engraving::InstrumentTrackIdSet>();
    mutable muse::testregistry::MethodMock<MockSignature31> m_method31;
public:
    auto tracksDataChanged() const -> async::Channel<engraving::InstrumentTrackIdSet> override
    {
        return m_method31.invoke(this, "tracksDataChanged");
    }

private:
    using MockSignature32 = const engraving::InstrumentTrackId&();
    mutable muse::testregistry::MethodMock<MockSignature32> m_method32;
public:
    auto metronomeTrackId() const -> const engraving::InstrumentTrackId & override
    {
        return m_method32.invoke(this, "metronomeTrackId");
    }

private:
    using MockSignature33 = engraving::InstrumentTrackId(const ID&);
    mutable muse::testregistry::MethodMock<MockSignature33> m_method33;
    using MockArgument33_0 = muse::testregistry::MethodMock<MockSignature33>::Argument<0>;
public:
    auto chordSymbolsTrackId(MockArgument33_0 argument0) const -> engraving::InstrumentTrackId override
    {
        return m_method33.invoke(this, "chordSymbolsTrackId", std::forward<MockArgument33_0>(argument0));
    }

private:
    using MockSignature34 = bool (const engraving::InstrumentTrackId&);
    mutable muse::testregistry::MethodMock<MockSignature34> m_method34;
    using MockArgument34_0 = muse::testregistry::MethodMock<MockSignature34>::Argument<0>;
public:
    auto isChordSymbolsTrack(MockArgument34_0 argument0) const -> bool override
    {
        return m_method34.invoke(this, "isChordSymbolsTrack", std::forward<MockArgument34_0>(argument0));
    }

private:
    using MockSignature35 = const mpe::PlaybackData&(const engraving::InstrumentTrackId&);
    mutable muse::testregistry::MethodMock<MockSignature35> m_method35;
    using MockArgument35_0 = muse::testregistry::MethodMock<MockSignature35>::Argument<0>;
public:
    auto trackPlaybackData(MockArgument35_0 argument0) const -> const mpe::PlaybackData & override
    {
        return m_method35.invoke(this, "trackPlaybackData", std::forward<MockArgument35_0>(argument0));
    }

private:
    using MockSignature36 = std::vector<muse::midi::note_idx_t>(audio::secs_t, const engraving::InstrumentTrackIdSet&);
    mutable muse::testregistry::MethodMock<MockSignature36> m_method36;
    using MockArgument36_0 = muse::testregistry::MethodMock<MockSignature36>::Argument<0>;
    using MockArgument36_1 = muse::testregistry::MethodMock<MockSignature36>::Argument<1>;
public:
    auto activePlaybackPitches(MockArgument36_0 argument0, MockArgument36_1 argument1) const -> std::vector<muse::midi::note_idx_t> override
    {
        return m_method36.invoke(this, "activePlaybackPitches", std::forward<MockArgument36_0>(argument0),
                                 std::forward<MockArgument36_1>(argument1));
    }

    auto gmock_activePlaybackPitches(::testing::Matcher<MockArgument36_0> matcher0,
                                     ::testing::Matcher<MockArgument36_1> matcher1) const -> ::testing::MockSpec<MockSignature36>
    {
        return m_method36.expect(this, std::move(matcher0), std::move(matcher1));
    }

private:
    using MockSignature37 = std::vector<engraving::InstrumentTrackIdSet>(const engraving::InstrumentTrackIdSet&);
    mutable muse::testregistry::MethodMock<MockSignature37> m_method37;
    using MockArgument37_0 = muse::testregistry::MethodMock<MockSignature37>::Argument<0>;
public:
    auto playbackTrackLayers(MockArgument37_0 argument0) const -> std::vector<engraving::InstrumentTrackIdSet> override
    {
        return m_method37.invoke(this, "playbackTrackLayers", std::forward<MockArgument37_0>(argument0));
    }

    auto gmock_playbackTrackLayers(::testing::Matcher<MockArgument37_0> matcher0) const -> ::testing::MockSpec<MockSignature37>
    {
        return m_method37.expect(this, std::move(matcher0));
    }

private:
    using MockSignature38 = void (const std::vector<const engraving::EngravingItem*>&, mpe::duration_t, bool);
    mutable muse::testregistry::MethodMock<MockSignature38> m_method38;
    using MockArgument38_0 = muse::testregistry::MethodMock<MockSignature38>::Argument<0>;
    using MockArgument38_1 = muse::testregistry::MethodMock<MockSignature38>::Argument<1>;
    using MockArgument38_2 = muse::testregistry::MethodMock<MockSignature38>::Argument<2>;
public:
    auto triggerEventsForItems(MockArgument38_0 argument0, MockArgument38_1 argument1, MockArgument38_2 argument2) -> void override
    {
        m_method38.invoke(this, "triggerEventsForItems", std::forward<MockArgument38_0>(argument0),
                          std::forward<MockArgument38_1>(argument1), std::forward<MockArgument38_2>(argument2));
    }

private:
    using MockSignature39 = void (muse::midi::tick_t);
    mutable muse::testregistry::MethodMock<MockSignature39> m_method39;
    using MockArgument39_0 = muse::testregistry::MethodMock<MockSignature39>::Argument<0>;
public:
    auto triggerMetronome(MockArgument39_0 argument0) -> void override
    {
        m_method39.invoke(this, "triggerMetronome", std::forward<MockArgument39_0>(argument0));
    }

private:
    using MockSignature40 = void (muse::midi::tick_t, secs_t&);
    mutable muse::testregistry::MethodMock<MockSignature40> m_method40;
    using MockArgument40_0 = muse::testregistry::MethodMock<MockSignature40>::Argument<0>;
    using MockArgument40_1 = muse::testregistry::MethodMock<MockSignature40>::Argument<1>;
public:
    auto triggerCountIn(MockArgument40_0 argument0, MockArgument40_1 argument1) -> void override
    {
        m_method40.invoke(this, "triggerCountIn", std::forward<MockArgument40_0>(argument0), std::forward<MockArgument40_1>(argument1));
    }

private:
    using MockSignature41 = secs_t(bool);
    mutable muse::testregistry::MethodMock<MockSignature41> m_method41;
    using MockArgument41_0 = muse::testregistry::MethodMock<MockSignature41>::Argument<0>;
public:
    auto setExportCountIn(MockArgument41_0 argument0) -> secs_t override
    {
        return m_method41.invoke(this, "setExportCountIn", std::forward<MockArgument41_0>(argument0));
    }

private:
    using MockSignature42 = void (const mpe::ControllerChangeEventList&, engraving::staff_idx_t, int);
    mutable muse::testregistry::MethodMock<MockSignature42> m_method42;
    using MockArgument42_0 = muse::testregistry::MethodMock<MockSignature42>::Argument<0>;
    using MockArgument42_1 = muse::testregistry::MethodMock<MockSignature42>::Argument<1>;
    using MockArgument42_2 = muse::testregistry::MethodMock<MockSignature42>::Argument<2>;
public:
    auto triggerControllers(MockArgument42_0 argument0, MockArgument42_1 argument1, MockArgument42_2 argument2) -> void override
    {
        m_method42.invoke(this, "triggerControllers", std::forward<MockArgument42_0>(argument0), std::forward<MockArgument42_1>(argument1),
                          std::forward<MockArgument42_2>(argument2));
    }

private:
    using MockSignature43 = engraving::InstrumentTrackIdSet();
    mutable muse::testregistry::MethodMock<MockSignature43> m_method43;
public:
    auto existingTrackIdSet() const -> engraving::InstrumentTrackIdSet override
    {
        return m_method43.invoke(this, "existingTrackIdSet");
    }

private:
    using MockSignature44 = async::Channel<engraving::InstrumentTrackId>();
    mutable muse::testregistry::MethodMock<MockSignature44> m_method44;
public:
    auto trackAdded() const -> async::Channel<engraving::InstrumentTrackId> override
    {
        return m_method44.invoke(this, "trackAdded");
    }

private:
    using MockSignature45 = async::Channel<engraving::InstrumentTrackId>();
    mutable muse::testregistry::MethodMock<MockSignature45> m_method45;
public:
    auto trackRemoved() const -> async::Channel<engraving::InstrumentTrackId> override
    {
        return m_method45.invoke(this, "trackRemoved");
    }

private:
    using MockSignature46 = audio::secs_t();
    mutable muse::testregistry::MethodMock<MockSignature46> m_method46;
public:
    auto totalPlayTime() const -> audio::secs_t override
    {
        return m_method46.invoke(this, "totalPlayTime");
    }

private:
    using MockSignature47 = async::Channel<audio::secs_t>();
    mutable muse::testregistry::MethodMock<MockSignature47> m_method47;
public:
    auto totalPlayTimeChanged() const -> async::Channel<audio::secs_t> override
    {
        return m_method47.invoke(this, "totalPlayTimeChanged");
    }

private:
    using MockSignature48 = audio::secs_t(muse::midi::tick_t);
    mutable muse::testregistry::MethodMock<MockSignature48> m_method48;
    using MockArgument48_0 = muse::testregistry::MethodMock<MockSignature48>::Argument<0>;
public:
    auto playedTickToSec(MockArgument48_0 argument0) const -> audio::secs_t override
    {
        return m_method48.invoke(this, "playedTickToSec", std::forward<MockArgument48_0>(argument0));
    }

private:
    using MockSignature49 = muse::midi::tick_t(audio::secs_t);
    mutable muse::testregistry::MethodMock<MockSignature49> m_method49;
    using MockArgument49_0 = muse::testregistry::MethodMock<MockSignature49>::Argument<0>;
public:
    auto secToPlayedTick(MockArgument49_0 argument0) const -> muse::midi::tick_t override
    {
        return m_method49.invoke(this, "secToPlayedTick", std::forward<MockArgument49_0>(argument0));
    }

private:
    using MockSignature50 = muse::midi::tick_t(audio::secs_t);
    mutable muse::testregistry::MethodMock<MockSignature50> m_method50;
    using MockArgument50_0 = muse::testregistry::MethodMock<MockSignature50>::Argument<0>;
public:
    auto secToTick(MockArgument50_0 argument0) const -> muse::midi::tick_t override
    {
        return m_method50.invoke(this, "secToTick", std::forward<MockArgument50_0>(argument0));
    }

private:
    using MockSignature51 = RetVal<muse::midi::tick_t>(muse::midi::tick_t);
    mutable muse::testregistry::MethodMock<MockSignature51> m_method51;
    using MockArgument51_0 = muse::testregistry::MethodMock<MockSignature51>::Argument<0>;
public:
    auto playPositionTickByRawTick(MockArgument51_0 argument0) const -> RetVal<muse::midi::tick_t> override
    {
        return m_method51.invoke(this, "playPositionTickByRawTick", std::forward<MockArgument51_0>(argument0));
    }

private:
    using MockSignature52 = RetVal<muse::midi::tick_t>(const engraving::EngravingItem*);
    mutable muse::testregistry::MethodMock<MockSignature52> m_method52;
    using MockArgument52_0 = muse::testregistry::MethodMock<MockSignature52>::Argument<0>;
public:
    auto playPositionTickByElement(MockArgument52_0 argument0) const -> RetVal<muse::midi::tick_t> override
    {
        return m_method52.invoke(this, "playPositionTickByElement", std::forward<MockArgument52_0>(argument0));
    }

private:
    using MockSignature53 = void (LoopBoundaryType, muse::midi::tick_t);
    mutable muse::testregistry::MethodMock<MockSignature53> m_method53;
    using MockArgument53_0 = muse::testregistry::MethodMock<MockSignature53>::Argument<0>;
    using MockArgument53_1 = muse::testregistry::MethodMock<MockSignature53>::Argument<1>;
public:
    auto addLoopBoundary(MockArgument53_0 argument0, MockArgument53_1 argument1) -> void override
    {
        m_method53.invoke(this, "addLoopBoundary", std::forward<MockArgument53_0>(argument0), std::forward<MockArgument53_1>(argument1));
    }

private:
    using MockSignature54 = void (bool);
    mutable muse::testregistry::MethodMock<MockSignature54> m_method54;
    using MockArgument54_0 = muse::testregistry::MethodMock<MockSignature54>::Argument<0>;
public:
    auto setLoopBoundariesEnabled(MockArgument54_0 argument0) -> void override
    {
        m_method54.invoke(this, "setLoopBoundariesEnabled", std::forward<MockArgument54_0>(argument0));
    }

private:
    using MockSignature55 = bool ();
    mutable muse::testregistry::MethodMock<MockSignature55> m_method55;
public:
    auto isLoopEnabled() const -> bool override
    {
        return m_method55.invoke(this, "isLoopEnabled");
    }

private:
    using MockSignature56 = const LoopBoundaries&();
    mutable muse::testregistry::MethodMock<MockSignature56> m_method56;
public:
    auto loopBoundaries() const -> const LoopBoundaries& override
    {
        return m_method56.invoke(this, "loopBoundaries");
    }

private:
    using MockSignature57 = async::Notification();
    mutable muse::testregistry::MethodMock<MockSignature57> m_method57;
public:
    auto loopBoundariesChanged() const -> async::Notification override
    {
        return m_method57.invoke(this, "loopBoundariesChanged");
    }

private:
    using MockSignature58 = const Tempo&(muse::midi::tick_t);
    mutable muse::testregistry::MethodMock<MockSignature58> m_method58;
    using MockArgument58_0 = muse::testregistry::MethodMock<MockSignature58>::Argument<0>;
public:
    auto multipliedTempo(MockArgument58_0 argument0) const -> const Tempo& override
    {
        return m_method58.invoke(this, "multipliedTempo", std::forward<MockArgument58_0>(argument0));
    }

private:
    using MockSignature59 = engraving::MeasureBeat(muse::midi::tick_t);
    mutable muse::testregistry::MethodMock<MockSignature59> m_method59;
    using MockArgument59_0 = muse::testregistry::MethodMock<MockSignature59>::Argument<0>;
public:
    auto beat(MockArgument59_0 argument0) const -> engraving::MeasureBeat override
    {
        return m_method59.invoke(this, "beat", std::forward<MockArgument59_0>(argument0));
    }

private:
    using MockSignature60 = muse::midi::tick_t(int, int);
    mutable muse::testregistry::MethodMock<MockSignature60> m_method60;
    using MockArgument60_0 = muse::testregistry::MethodMock<MockSignature60>::Argument<0>;
    using MockArgument60_1 = muse::testregistry::MethodMock<MockSignature60>::Argument<1>;
public:
    auto beatToRawTick(MockArgument60_0 argument0, MockArgument60_1 argument1) const -> muse::midi::tick_t override
    {
        return m_method60.invoke(this, "beatToRawTick", std::forward<MockArgument60_0>(argument0),
                                 std::forward<MockArgument60_1>(argument1));
    }

private:
    using MockSignature61 = double ();
    mutable muse::testregistry::MethodMock<MockSignature61> m_method61;
public:
    auto tempoMultiplier() const -> double override
    {
        return m_method61.invoke(this, "tempoMultiplier");
    }

private:
    using MockSignature62 = void (double);
    mutable muse::testregistry::MethodMock<MockSignature62> m_method62;
    using MockArgument62_0 = muse::testregistry::MethodMock<MockSignature62>::Argument<0>;
public:
    auto setTempoMultiplier(MockArgument62_0 argument0) -> void override
    {
        m_method62.invoke(this, "setTempoMultiplier", std::forward<MockArgument62_0>(argument0));
    }

private:
    using MockSignature63 = void (const std::vector<engraving::StaffText*>&);
    mutable muse::testregistry::MethodMock<MockSignature63> m_method63;
    using MockArgument63_0 = muse::testregistry::MethodMock<MockSignature63>::Argument<0>;
public:
    auto addSoundFlags(MockArgument63_0 argument0) -> void override
    {
        m_method63.invoke(this, "addSoundFlags", std::forward<MockArgument63_0>(argument0));
    }

private:
    using MockSignature64 = void (const engraving::InstrumentTrackIdSet&);
    mutable muse::testregistry::MethodMock<MockSignature64> m_method64;
    using MockArgument64_0 = muse::testregistry::MethodMock<MockSignature64>::Argument<0>;
public:
    auto removeSoundFlags(MockArgument64_0 argument0) -> void override
    {
        m_method64.invoke(this, "removeSoundFlags", std::forward<MockArgument64_0>(argument0));
    }

private:
    using MockSignature65 = bool (const engraving::InstrumentTrackIdSet&);
    mutable muse::testregistry::MethodMock<MockSignature65> m_method65;
    using MockArgument65_0 = muse::testregistry::MethodMock<MockSignature65>::Argument<0>;
public:
    auto hasSoundFlags(MockArgument65_0 argument0) -> bool override
    {
        return m_method65.invoke(this, "hasSoundFlags", std::forward<MockArgument65_0>(argument0));
    }
};

class MasterNotationMock : public IMasterNotation
{
public:
    MasterNotationMock() = default;
    virtual ~MasterNotationMock() = default;
    MasterNotationMock(const MasterNotationMock&) = delete;
    MasterNotationMock(MasterNotationMock&&) = delete;
    auto operator=(const MasterNotationMock&) -> MasterNotationMock& = delete;
    auto operator=(MasterNotationMock&&) -> MasterNotationMock& = delete;
private:
    using MockSignature66 = project::INotationProject * ();
    mutable muse::testregistry::MethodMock<MockSignature66> m_method66;
public:
    auto project() const -> project::INotationProject* override
    {
        return m_method66.invoke(this, "project");
    }

private:
    using MockSignature67 = Ret(engraving::MasterScore*, const ScoreCreateOptions&);
    mutable muse::testregistry::MethodMock<MockSignature67> m_method67;
    using MockArgument67_0 = muse::testregistry::MethodMock<MockSignature67>::Argument<0>;
    using MockArgument67_1 = muse::testregistry::MethodMock<MockSignature67>::Argument<1>;
public:
    auto setupNewScore(MockArgument67_0 argument0, MockArgument67_1 argument1) -> Ret override
    {
        return m_method67.invoke(this, "setupNewScore", std::forward<MockArgument67_0>(argument0),
                                 std::forward<MockArgument67_1>(argument1));
    }

private:
    using MockSignature68 = void (engraving::MasterScore*, const ScoreCreateOptions&, bool);
    mutable muse::testregistry::MethodMock<MockSignature68> m_method68;
    using MockArgument68_0 = muse::testregistry::MethodMock<MockSignature68>::Argument<0>;
    using MockArgument68_1 = muse::testregistry::MethodMock<MockSignature68>::Argument<1>;
    using MockArgument68_2 = muse::testregistry::MethodMock<MockSignature68>::Argument<2>;
public:
    auto applyOptions(MockArgument68_0 argument0, MockArgument68_1 argument1, MockArgument68_2 argument2) -> void override
    {
        m_method68.invoke(this, "applyOptions", std::forward<MockArgument68_0>(argument0), std::forward<MockArgument68_1>(argument1),
                          std::forward<MockArgument68_2>(argument2));
    }

private:
    using MockSignature69 = engraving::MasterScore * ();
    mutable muse::testregistry::MethodMock<MockSignature69> m_method69;
public:
    auto masterScore() const -> engraving::MasterScore* override
    {
        return m_method69.invoke(this, "masterScore");
    }

private:
    using MockSignature70 = void (engraving::MasterScore*);
    mutable muse::testregistry::MethodMock<MockSignature70> m_method70;
    using MockArgument70_0 = muse::testregistry::MethodMock<MockSignature70>::Argument<0>;
public:
    auto setMasterScore(MockArgument70_0 argument0) -> void override
    {
        m_method70.invoke(this, "setMasterScore", std::forward<MockArgument70_0>(argument0));
    }

private:
    using MockSignature71 = INotationPtr();
    mutable muse::testregistry::MethodMock<MockSignature71> m_method71;
public:
    auto notation() -> INotationPtr override
    {
        return m_method71.invoke(this, "notation");
    }

private:
    using MockSignature72 = int ();
    mutable muse::testregistry::MethodMock<MockSignature72> m_method72;
public:
    auto mscVersion() const -> int override
    {
        return m_method72.invoke(this, "mscVersion");
    }

private:
    using MockSignature73 = IExcerptNotationPtr(const QString&);
    mutable muse::testregistry::MethodMock<MockSignature73> m_method73;
    using MockArgument73_0 = muse::testregistry::MethodMock<MockSignature73>::Argument<0>;
public:
    auto createEmptyExcerpt(MockArgument73_0 argument0) const -> IExcerptNotationPtr override
    {
        return m_method73.invoke(this, "createEmptyExcerpt", std::forward<MockArgument73_0>(argument0));
    }

private:
    using MockSignature74 = const ExcerptNotationList&();
    mutable muse::testregistry::MethodMock<MockSignature74> m_method74;
public:
    auto excerpts() const -> const ExcerptNotationList& override
    {
        return m_method74.invoke(this, "excerpts");
    }

private:
    using MockSignature75 = async::Notification();
    mutable muse::testregistry::MethodMock<MockSignature75> m_method75;
public:
    auto excerptsChanged() const -> async::Notification override
    {
        return m_method75.invoke(this, "excerptsChanged");
    }

private:
    using MockSignature76 = const ExcerptNotationList&();
    mutable muse::testregistry::MethodMock<MockSignature76> m_method76;
public:
    auto potentialExcerpts() const -> const ExcerptNotationList& override
    {
        return m_method76.invoke(this, "potentialExcerpts");
    }

private:
    using MockSignature77 = void (const ExcerptNotationList&);
    mutable muse::testregistry::MethodMock<MockSignature77> m_method77;
    using MockArgument77_0 = muse::testregistry::MethodMock<MockSignature77>::Argument<0>;
public:
    auto initExcerpts(MockArgument77_0 argument0) -> void override
    {
        m_method77.invoke(this, "initExcerpts", std::forward<MockArgument77_0>(argument0));
    }

private:
    using MockSignature78 = void (const ExcerptNotationList&);
    mutable muse::testregistry::MethodMock<MockSignature78> m_method78;
    using MockArgument78_0 = muse::testregistry::MethodMock<MockSignature78>::Argument<0>;
public:
    auto setExcerpts(MockArgument78_0 argument0) -> void override
    {
        m_method78.invoke(this, "setExcerpts", std::forward<MockArgument78_0>(argument0));
    }

private:
    using MockSignature79 = void (IExcerptNotationPtr);
    mutable muse::testregistry::MethodMock<MockSignature79> m_method79;
    using MockArgument79_0 = muse::testregistry::MethodMock<MockSignature79>::Argument<0>;
public:
    auto resetExcerpt(MockArgument79_0 argument0) -> void override
    {
        m_method79.invoke(this, "resetExcerpt", std::forward<MockArgument79_0>(argument0));
    }

private:
    using MockSignature80 = void (ExcerptNotationList&);
    mutable muse::testregistry::MethodMock<MockSignature80> m_method80;
    using MockArgument80_0 = muse::testregistry::MethodMock<MockSignature80>::Argument<0>;
public:
    auto sortExcerpts(MockArgument80_0 argument0) -> void override
    {
        m_method80.invoke(this, "sortExcerpts", std::forward<MockArgument80_0>(argument0));
    }

private:
    using MockSignature81 = void (const INotationPtr, bool);
    mutable muse::testregistry::MethodMock<MockSignature81> m_method81;
    using MockArgument81_0 = muse::testregistry::MethodMock<MockSignature81>::Argument<0>;
    using MockArgument81_1 = muse::testregistry::MethodMock<MockSignature81>::Argument<1>;
public:
    auto setExcerptIsOpen(MockArgument81_0 argument0, MockArgument81_1 argument1) -> void override
    {
        m_method81.invoke(this, "setExcerptIsOpen", std::forward<MockArgument81_0>(argument0), std::forward<MockArgument81_1>(argument1));
    }

private:
    using MockSignature82 = INotationPartsPtr();
    mutable muse::testregistry::MethodMock<MockSignature82> m_method82;
public:
    auto parts() const -> INotationPartsPtr override
    {
        return m_method82.invoke(this, "parts");
    }

private:
    using MockSignature83 = bool ();
    mutable muse::testregistry::MethodMock<MockSignature83> m_method83;
public:
    auto hasParts() const -> bool override
    {
        return m_method83.invoke(this, "hasParts");
    }

private:
    using MockSignature84 = async::Notification();
    mutable muse::testregistry::MethodMock<MockSignature84> m_method84;
public:
    auto hasPartsChanged() const -> async::Notification override
    {
        return m_method84.invoke(this, "hasPartsChanged");
    }

private:
    using MockSignature85 = INotationPlaybackPtr();
    mutable muse::testregistry::MethodMock<MockSignature85> m_method85;
public:
    auto playback() const -> INotationPlaybackPtr override
    {
        return m_method85.invoke(this, "playback");
    }

    auto gmock_playback() const -> ::testing::MockSpec<MockSignature85>
    {
        return m_method85.expect(this);
    }

private:
    using MockSignature86 = void (const INotationPtr);
    mutable muse::testregistry::MethodMock<MockSignature86> m_method86;
    using MockArgument86_0 = muse::testregistry::MethodMock<MockSignature86>::Argument<0>;
public:
    auto initNotationSoloMuteState(MockArgument86_0 argument0) -> void override
    {
        m_method86.invoke(this, "initNotationSoloMuteState", std::forward<MockArgument86_0>(argument0));
    }
};

auto makeTrackId(std::uint64_t partId, const char16_t* instrumentId) -> engraving::InstrumentTrackId
{
    engraving::InstrumentTrackId result;
    result.partId = ID(partId);
    result.instrumentId = String(instrumentId);
    return result;
}

class PianoKeyboardControllerTests : public ::testing::Test
{
    struct State {
        std::unique_ptr<PianoKeyboardController> m_controller;
        modularity::ContextPtr m_iocContext;
        std::shared_ptr<PlaybackStateFake> m_playbackState;
        std::shared_ptr<GlobalContextFake> m_globalContext;
        std::shared_ptr<NiceMock<NotationPlaybackMock> > m_notationPlayback;
        std::shared_ptr<NiceMock<MasterNotationMock> > m_masterNotation;
        std::shared_ptr<NiceMock<NotationMock> > m_notation;
        std::shared_ptr<NotationSoloMuteStateFake> m_soloMuteState;
        std::shared_ptr<NiceMock<NotationInteractionMock> > m_interaction;
        std::shared_ptr<NotationMidiInputFake> m_midiInput;
        std::shared_ptr<NiceMock<playback::PlaybackControllerMock> > m_playbackController;
        std::shared_ptr<NiceMock<NotationConfigurationMock> > m_configuration;
        async::Notification m_selectionChanged;
        async::Notification m_playChordSymbolsChanged;
        async::Channel<bool> m_playbackInitedChanged;
        async::Channel<audio::TrackId> m_trackAdded;
        async::Channel<audio::TrackId> m_trackRemoved;
        engraving::InstrumentTrackIdSet m_audibleTracks;
        std::int64_t m_keyStatesChangedCount = 0;
        async::Asyncable receiver;
    };
    State m_state;

protected:
    auto state() [[clang::lifetimebound]]->State & { return m_state; }
    void expectKeyState(piano_key_t key, KeyState expected)
    {
        EXPECT_EQ(state().m_controller->keyState(key), expected);
    }

    void expectPlaybackLayer(piano_key_t key, size_t layer)
    {
        EXPECT_EQ(state().m_controller->keyPlaybackLayer(key), layer);
    }

    void SetUp() override
    {
        static modularity::IoCID nextContextId = FIRST_TEST_CONTEXT_ID;
        state().m_iocContext = std::make_shared<modularity::Context>(nextContextId++);

        state().m_playbackState = std::make_shared<PlaybackStateFake>();
        state().m_globalContext = std::make_shared<GlobalContextFake>();
        state().m_globalContext->setPlaybackState(state().m_playbackState);

        state().m_notationPlayback = std::make_shared<NiceMock<NotationPlaybackMock> >();
        ON_CALL(*state().m_notationPlayback,
                playbackTrackLayers(_)).WillByDefault(
            [](const engraving::InstrumentTrackIdSet& tracks) -> std::vector<engraving::InstrumentTrackIdSet> {
            return std::vector<engraving::InstrumentTrackIdSet> { tracks };
        });
        state().m_masterNotation = std::make_shared<NiceMock<MasterNotationMock> >();
        ON_CALL(*state().m_masterNotation, playback()).WillByDefault(Return(state().m_notationPlayback));
        state().m_globalContext->setCurrentMasterNotation(state().m_masterNotation);

        state().m_soloMuteState = std::make_shared<NotationSoloMuteStateFake>();
        state().m_interaction = std::make_shared<NiceMock<NotationInteractionMock> >();
        auto const selection = std::make_shared<NiceMock<NotationSelectionMock> >();
        ON_CALL(*selection, isNone()).WillByDefault(Return(true));
        ON_CALL(*state().m_interaction, selection()).WillByDefault(Return(selection));
        state().m_midiInput = std::make_shared<NotationMidiInputFake>();
        state().m_notation = std::make_shared<NiceMock<NotationMock> >();
        ON_CALL(*state().m_notation, soloMuteState()).WillByDefault(Return(state().m_soloMuteState));
        ON_CALL(*state().m_notation, interaction()).WillByDefault(Return(state().m_interaction));
        ON_CALL(*state().m_notation, midiInput()).WillByDefault(Return(state().m_midiInput));
        ON_CALL(*state().m_interaction, selectionChanged()).WillByDefault(Return(state().m_selectionChanged));
        state().m_globalContext->setCurrentNotation(state().m_notation);

        state().m_playbackController = std::make_shared<NiceMock<playback::PlaybackControllerMock> >();
        state().m_audibleTracks = { makeTrackId(1, u"piano") };
        ON_CALL(*state().m_playbackController, audibleInstrumentTrackIds()).WillByDefault(Return(state().m_audibleTracks));
        ON_CALL(*state().m_playbackController, playbackInitedChanged()).WillByDefault(Return(state().m_playbackInitedChanged));
        ON_CALL(*state().m_playbackController, trackAdded()).WillByDefault(Return(state().m_trackAdded));
        ON_CALL(*state().m_playbackController, trackRemoved()).WillByDefault(Return(state().m_trackRemoved));

        modularity::ioc(state().m_iocContext)->registerExport<context::IGlobalContext>("piano_keyboard_tests", state().m_globalContext);
        modularity::ioc(state().m_iocContext)->registerExport<playback::IPlaybackController>("piano_keyboard_tests",
                                                                                             state().m_playbackController);

        state().m_configuration = std::make_shared<NiceMock<NotationConfigurationMock> >();
        ON_CALL(*state().m_configuration, isCountInEnabled()).WillByDefault(Return(false));
        ON_CALL(*state().m_configuration, isPlayChordSymbolsChanged()).WillByDefault(Return(state().m_playChordSymbolsChanged));

        state().m_controller = std::make_unique<PianoKeyboardController>(state().m_iocContext);
        state().m_controller->notationConfiguration.set(state().m_configuration);
        state().m_controller->keyStatesChanged().onNotify(&state().receiver, [this](auto&&...) -> void {
            ++state().m_keyStatesChangedCount;
        });
        state().m_controller->init();
    }

    void TearDown() override
    {
        if (state().m_controller) {
            state().m_controller->keyStatesChanged().disconnect(&state().receiver);
        }
        state().m_controller.reset();
        modularity::ioc(state().m_iocContext)->reset();
        modularity::removeIoC(state().m_iocContext);
    }

    void enableTracking()
    {
        state().m_controller->setPlaybackTrackingEnabled(true);
    }
};

namespace {
class RunningQueriesImmediatelyAndUsesAudibleTracks final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        constexpr double INITIAL_QUERY_POSITION = 1.25;
        enableTracking();
        state().m_playbackState->setPosition(INITIAL_QUERY_POSITION);

        EXPECT_CALL(*state().m_playbackController, audibleInstrumentTrackIds())
        .WillOnce(Return(state().m_audibleTracks));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(INITIAL_QUERY_POSITION), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH, E4_PITCH }));

        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);

        expectPlaybackLayer(MIDDLE_C_PITCH, 2U);
        expectPlaybackLayer(E4_PITCH, 2U);
        expectKeyState(F4_PITCH, KeyState::None);
        expectPlaybackLayer(F4_PITCH, 0U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 1);
    }
};
}

namespace {
class CountInWaitsForFirstDifferentPosition final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        constexpr double COUNT_IN_POSITION = 3.0;
        constexpr double FIRST_COUNT_IN_ADVANCE_POSITION = 3.1;
        ON_CALL(*state().m_configuration, isCountInEnabled()).WillByDefault(Return(true));
        enableTracking();
        state().m_playbackState->setPosition(COUNT_IN_POSITION);

        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _)).Times(0);
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        state().m_playbackState->setPosition(COUNT_IN_POSITION);
        EXPECT_EQ(state().m_keyStatesChangedCount, 0);

        testing::Mock::VerifyAndClearExpectations(state().m_notationPlayback.get());
        EXPECT_CALL(*state().m_notationPlayback,
                    activePlaybackPitches(audio::secs_t(FIRST_COUNT_IN_ADVANCE_POSITION), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { G4_PITCH }));

        state().m_playbackState->setPosition(FIRST_COUNT_IN_ADVANCE_POSITION);

        expectPlaybackLayer(G4_PITCH, 2U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 1);
    }
};
}

namespace {
class ResumeFromPauseWaitsForCountInAgain final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        constexpr double COUNT_IN_POSITION = 3.0;
        constexpr double FIRST_COUNT_IN_ADVANCE_POSITION = 3.1;
        constexpr double RESUMED_COUNT_IN_ADVANCE_POSITION = 3.2;
        ON_CALL(*state().m_configuration, isCountInEnabled()).WillByDefault(Return(true));
        enableTracking();
        state().m_playbackState->setPosition(COUNT_IN_POSITION);

        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _)).Times(0);
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        state().m_playbackState->setPosition(COUNT_IN_POSITION);

        testing::Mock::VerifyAndClearExpectations(state().m_notationPlayback.get());
        EXPECT_CALL(*state().m_notationPlayback,
                    activePlaybackPitches(audio::secs_t(FIRST_COUNT_IN_ADVANCE_POSITION), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { G4_PITCH }));
        state().m_playbackState->setPosition(FIRST_COUNT_IN_ADVANCE_POSITION);
        state().m_playbackState->setStatus(audio::PlaybackStatus::Paused);

        testing::Mock::VerifyAndClearExpectations(state().m_notationPlayback.get());
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _)).Times(0);
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        state().m_playbackState->setPosition(FIRST_COUNT_IN_ADVANCE_POSITION);

        testing::Mock::VerifyAndClearExpectations(state().m_notationPlayback.get());
        EXPECT_CALL(*state().m_notationPlayback,
                    activePlaybackPitches(audio::secs_t(RESUMED_COUNT_IN_ADVANCE_POSITION), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { A4_PITCH }));
        state().m_playbackState->setPosition(RESUMED_COUNT_IN_ADVANCE_POSITION);

        expectKeyState(G4_PITCH, KeyState::None);
        expectPlaybackLayer(G4_PITCH, 0U);
        expectPlaybackLayer(A4_PITCH, 2U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 3);
    }
};
}

namespace {
class PositionChangesAreIgnoredUnlessRunningAndSameKeysDoNotNotify final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        constexpr double PAUSED_POSITION = 2.0;
        constexpr double RUNNING_POSITION = 2.5;
        enableTracking();

        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _)).Times(0);
        state().m_playbackState->setPosition(1.0);
        state().m_playbackState->setStatus(audio::PlaybackStatus::Paused);
        state().m_playbackState->setPosition(PAUSED_POSITION);
        EXPECT_EQ(state().m_keyStatesChangedCount, 0);

        testing::Mock::VerifyAndClearExpectations(state().m_notationPlayback.get());
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _))
        .Times(2)
        .WillRepeatedly(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));

        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        state().m_playbackState->setPosition(RUNNING_POSITION);
        state().m_playbackState->setPosition(RUNNING_POSITION);

        expectPlaybackLayer(MIDDLE_C_PITCH, 2U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 1);
    }
};
}

namespace {
class PositionChangesReuseCachedAudibleTracks final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        constexpr double SECOND_QUERY_POSITION = 2.0;
        constexpr double THIRD_QUERY_POSITION = 3.0;
        enableTracking();
        state().m_playbackState->setPosition(1.0);

        EXPECT_CALL(*state().m_playbackController, audibleInstrumentTrackIds())
        .Times(1)
        .WillOnce(Return(state().m_audibleTracks));
        EXPECT_CALL(*state().m_notationPlayback, playbackTrackLayers(state().m_audibleTracks))
        .Times(1)
        .WillOnce(Return(std::vector<engraving::InstrumentTrackIdSet> { state().m_audibleTracks }));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(_, state().m_audibleTracks))
        .Times(3)
        .WillRepeatedly(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));

        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        state().m_playbackState->setPosition(SECOND_QUERY_POSITION);
        state().m_playbackState->setPosition(THIRD_QUERY_POSITION);
    }
};
}

namespace {
class PlaybackTrackChangesInvalidateAudibleTracksCache final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        enableTracking();
        state().m_playbackState->setPosition(1.0);
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);

        const engraving::InstrumentTrackIdSet replacementTracks = { makeTrackId(2, u"violin") };
        EXPECT_CALL(*state().m_playbackController, audibleInstrumentTrackIds())
        .WillOnce(Return(replacementTracks));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), replacementTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { G4_PITCH }));

        state().m_trackAdded.send(CHANGED_PLAYBACK_TRACK_ID);

        expectKeyState(MIDDLE_C_PITCH, KeyState::None);
        expectPlaybackLayer(MIDDLE_C_PITCH, 0U);
        expectPlaybackLayer(G4_PITCH, 2U);

        const engraving::InstrumentTrackIdSet removedTrackResult = { makeTrackId(3, u"flute") };
        EXPECT_CALL(*state().m_playbackController, audibleInstrumentTrackIds())
        .WillOnce(Return(removedTrackResult));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), removedTrackResult))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { A4_PITCH }));

        state().m_trackRemoved.send(CHANGED_PLAYBACK_TRACK_ID);

        expectKeyState(G4_PITCH, KeyState::None);
        expectPlaybackLayer(G4_PITCH, 0U);
        expectPlaybackLayer(A4_PITCH, 2U);

        const engraving::InstrumentTrackIdSet initializedTrackResult = { makeTrackId(4, u"trumpet") };
        EXPECT_CALL(*state().m_playbackController, audibleInstrumentTrackIds())
        .WillOnce(Return(initializedTrackResult));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), initializedTrackResult))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { C5_PITCH }));

        state().m_playbackInitedChanged.send(true);

        expectKeyState(A4_PITCH, KeyState::None);
        expectPlaybackLayer(A4_PITCH, 0U);
        expectPlaybackLayer(C5_PITCH, 2U);
    }
};
}

namespace {
class PauseStopAndResumePreservePressedKey final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        state().m_controller->setPressedKey(MIDDLE_C_PITCH);
        enableTracking();
        state().m_playbackState->setPosition(1.0);
        ON_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _))
        .WillByDefault(Return(std::vector<muse::midi::note_idx_t> { E4_PITCH }));

        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        expectPlaybackLayer(MIDDLE_C_PITCH, 1U);
        expectPlaybackLayer(E4_PITCH, 2U);

        state().m_playbackState->setStatus(audio::PlaybackStatus::Paused);
        expectPlaybackLayer(MIDDLE_C_PITCH, 1U);
        expectKeyState(E4_PITCH, KeyState::None);
        expectPlaybackLayer(E4_PITCH, 0U);

        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        expectPlaybackLayer(E4_PITCH, 2U);

        state().m_playbackState->setStatus(audio::PlaybackStatus::Stopped);
        expectPlaybackLayer(MIDDLE_C_PITCH, 1U);
        expectKeyState(E4_PITCH, KeyState::None);
        expectPlaybackLayer(E4_PITCH, 0U);
    }
};
}

namespace {
class StoppedLiveMidiUsesOwnerLayerAndNotifies final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        ASSERT_EQ(state().m_playbackState->playbackStatus(), audio::PlaybackStatus::Stopped);
        expectPlaybackLayer(MIDDLE_C_PITCH, 0U);
        const auto notificationsBefore = state().m_keyStatesChangedCount;
        muse::midi::Event event;
        event.setMessageType(muse::midi::Event::MessageType::ChannelVoice10);
        event.setOpcode(muse::midi::Event::Opcode::NoteOn);
        event.setNote(MIDDLE_C_PITCH);
        event.setVelocity7(LIVE_NOTE_VELOCITY);

        state().m_midiInput->onMidiEventReceived(event);

        expectPlaybackLayer(MIDDLE_C_PITCH, 1U);
        EXPECT_EQ(state().m_keyStatesChangedCount, notificationsBefore + 1);
    }
};
}

namespace {
class StoppedSelectionWithoutStaffUsesStaffOneLayerForWholeChord final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        muse::ValCh<bool> useWrittenPitch;
        useWrittenPitch.val = true;
        ON_CALL(*state().m_configuration, midiUseWrittenPitch()).WillByDefault(Return(useWrittenPitch));

        std::unique_ptr<engraving::MasterScore> score(engraving::compat::ScoreAccess::createMasterScore(nullptr));
        auto const chord = engraving::Factory::makeChord(score->dummy()->segment());
        engraving::Note* note60 = engraving::Factory::createNote(chord.get());
        note60->setPitch(MIDDLE_C_PITCH);
        chord->add(note60);
        engraving::Note* note64 = engraving::Factory::createNote(chord.get());
        note64->setPitch(E4_PITCH);
        chord->add(note64);

        auto const selection = std::make_shared<NiceMock<NotationSelectionMock> >();
        ON_CALL(*selection, isNone()).WillByDefault(Return(false));
        ON_CALL(*selection, notes(_)).WillByDefault(Return(std::vector<engraving::Note*> { note60 }));
        ON_CALL(*state().m_interaction, selection()).WillByDefault(Return(selection));
        ASSERT_EQ(state().m_playbackState->playbackStatus(), audio::PlaybackStatus::Stopped);
        ASSERT_EQ(note60->staffIdx(), muse::nidx);

        state().m_selectionChanged.notify();

        EXPECT_FALSE(state().m_controller->isFromMidi());
        expectKeyState(MIDDLE_C_PITCH, KeyState::Selected);
        expectKeyState(E4_PITCH, KeyState::OtherInSelectedChord);
        expectPlaybackLayer(MIDDLE_C_PITCH, 2U);
        expectPlaybackLayer(E4_PITCH, 2U);
    }
};
}

namespace {
class StoppedMidiInputNotesUseOwnerLayerForWholeChord final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        muse::ValCh<bool> useWrittenPitch;
        useWrittenPitch.val = true;
        ON_CALL(*state().m_configuration, midiUseWrittenPitch()).WillByDefault(Return(useWrittenPitch));

        std::unique_ptr<engraving::MasterScore> score(engraving::compat::ScoreAccess::createMasterScore(nullptr));
        auto const chord = engraving::Factory::makeChord(score->dummy()->segment());
        engraving::Note* note60 = engraving::Factory::createNote(chord.get());
        note60->setPitch(MIDDLE_C_PITCH);
        chord->add(note60);
        engraving::Note* note64 = engraving::Factory::createNote(chord.get());
        note64->setPitch(E4_PITCH);
        chord->add(note64);
        ASSERT_EQ(state().m_playbackState->playbackStatus(), audio::PlaybackStatus::Stopped);
        ASSERT_EQ(note60->staffIdx(), muse::nidx);

        state().m_midiInput->sendNotes({ note60 });

        EXPECT_TRUE(state().m_controller->isFromMidi());
        expectKeyState(MIDDLE_C_PITCH, KeyState::Selected);
        expectKeyState(E4_PITCH, KeyState::OtherInSelectedChord);
        expectPlaybackLayer(MIDDLE_C_PITCH, 1U);
        expectPlaybackLayer(E4_PITCH, 1U);
    }
};
}

namespace {
class PlaybackPreservesSelectionAndMidiStates final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        muse::ValCh<bool> useWrittenPitch;
        useWrittenPitch.val = true;
        ON_CALL(*state().m_configuration, midiUseWrittenPitch()).WillByDefault(Return(useWrittenPitch));

        std::unique_ptr<engraving::MasterScore> score(engraving::compat::ScoreAccess::createMasterScore(nullptr));
        auto const chord = engraving::Factory::makeChord(score->dummy()->segment());
        engraving::Note* note60 = engraving::Factory::createNote(chord.get());
        note60->setPitch(MIDDLE_C_PITCH);
        chord->add(note60);
        engraving::Note* note64 = engraving::Factory::createNote(chord.get());
        note64->setPitch(E4_PITCH);
        chord->add(note64);

        auto const selection = std::make_shared<NiceMock<NotationSelectionMock> >();
        ON_CALL(*selection, isNone()).WillByDefault(Return(false));
        ON_CALL(*selection, notes(_)).WillByDefault(Return(std::vector<engraving::Note*> { note60 }));
        ON_CALL(*state().m_interaction, selection()).WillByDefault(Return(selection));
        state().m_selectionChanged.notify();

        expectKeyState(MIDDLE_C_PITCH, KeyState::Selected);
        expectKeyState(E4_PITCH, KeyState::OtherInSelectedChord);
        EXPECT_FALSE(state().m_controller->isFromMidi());

        enableTracking();
        state().m_playbackState->setPosition(1.0);
        ON_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _))
        .WillByDefault(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH, G4_PITCH }));
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);

        expectPlaybackLayer(MIDDLE_C_PITCH, 2U);
        expectKeyState(E4_PITCH, KeyState::None);
        expectPlaybackLayer(E4_PITCH, 0U);
        expectPlaybackLayer(G4_PITCH, 2U);

        state().m_midiInput->sendNotes({ note64 });
        EXPECT_TRUE(state().m_controller->isFromMidi());
        expectPlaybackLayer(MIDDLE_C_PITCH, 2U);
        expectKeyState(E4_PITCH, KeyState::None);
        expectPlaybackLayer(E4_PITCH, 0U);
        expectPlaybackLayer(G4_PITCH, 2U);

        state().m_playbackState->setStatus(audio::PlaybackStatus::Paused);
        EXPECT_TRUE(state().m_controller->isFromMidi());
        expectKeyState(MIDDLE_C_PITCH, KeyState::OtherInSelectedChord);
        expectKeyState(E4_PITCH, KeyState::Selected);
        expectKeyState(G4_PITCH, KeyState::None);
        expectPlaybackLayer(G4_PITCH, 0U);
    }
};
}

namespace {
class SeekReplacesPlaybackKeys final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        constexpr double SEEK_POSITION = 8.0;
        enableTracking();
        state().m_playbackState->setPosition(1.0);
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), _))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(SEEK_POSITION), _))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { C5_PITCH }));

        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        state().m_playbackState->setPosition(SEEK_POSITION);

        expectKeyState(MIDDLE_C_PITCH, KeyState::None);
        expectPlaybackLayer(MIDDLE_C_PITCH, 0U);
        expectPlaybackLayer(C5_PITCH, 2U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 2);
    }
};
}

namespace {
class AudibleTracksChangeRefreshesAtSamePosition final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        enableTracking();
        state().m_playbackState->setPosition(1.0);
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);

        const engraving::InstrumentTrackIdSet replacementTracks = { makeTrackId(2, u"violin") };
        EXPECT_CALL(*state().m_playbackController, audibleInstrumentTrackIds())
        .WillOnce(Return(replacementTracks));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), replacementTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { G4_PITCH }));

        state().m_soloMuteState->setTrackSoloMuteState(*replacementTracks.cbegin(), makeSoloMuteState(false, true));

        expectKeyState(MIDDLE_C_PITCH, KeyState::None);
        expectPlaybackLayer(MIDDLE_C_PITCH, 0U);
        expectPlaybackLayer(G4_PITCH, 2U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 2);
    }
};
}

namespace {
class ChordSymbolsConfigurationChangeRefreshesAtSamePosition final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        enableTracking();
        state().m_playbackState->setPosition(1.0);
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), _))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);

        const engraving::InstrumentTrackIdSet replacementTracks = { makeTrackId(2, u"chord-symbols") };
        EXPECT_CALL(*state().m_playbackController, audibleInstrumentTrackIds())
        .WillOnce(Return(replacementTracks));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), replacementTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { E4_PITCH }));

        state().m_playChordSymbolsChanged.notify();

        expectKeyState(MIDDLE_C_PITCH, KeyState::None);
        expectPlaybackLayer(MIDDLE_C_PITCH, 0U);
        expectPlaybackLayer(E4_PITCH, 2U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 2);
    }
};
}

namespace {
class SelectionChangeRefreshesRangePlaybackAtSamePosition final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        enableTracking();
        state().m_playbackState->setPosition(1.0);
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), _))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);

        const engraving::InstrumentTrackIdSet replacementTracks = { makeTrackId(2, u"violin") };
        EXPECT_CALL(*state().m_playbackController, audibleInstrumentTrackIds())
        .WillOnce(Return(replacementTracks));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), replacementTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { C5_PITCH }));

        state().m_selectionChanged.notify();

        expectKeyState(MIDDLE_C_PITCH, KeyState::None);
        expectPlaybackLayer(MIDDLE_C_PITCH, 0U);
        expectPlaybackLayer(C5_PITCH, 2U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 2);
    }
};
}

namespace {
class DisabledTrackingDoesNotQueryOrNotifyAndReopenRefreshes final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        constexpr double DISABLED_POSITION = 2.0;
        constexpr double REOPEN_POSITION = 2.1;
        state().m_playbackState->setPosition(DISABLED_POSITION);
        ON_CALL(*state().m_configuration, isCountInEnabled()).WillByDefault(Return(true));

        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _)).Times(0);
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        state().m_playbackState->setPosition(DISABLED_POSITION);
        state().m_playbackState->setPosition(REOPEN_POSITION);
        state().m_soloMuteState->setTrackSoloMuteState(*state().m_audibleTracks.cbegin(), makeSoloMuteState(true, false));
        state().m_playChordSymbolsChanged.notify();
        state().m_selectionChanged.notify();
        EXPECT_EQ(state().m_keyStatesChangedCount, 0);

        testing::Mock::VerifyAndClearExpectations(state().m_notationPlayback.get());
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(REOPEN_POSITION), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { A4_PITCH }));

        enableTracking();

        expectPlaybackLayer(A4_PITCH, 2U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 1);

        state().m_controller->setPlaybackTrackingEnabled(false);
        expectKeyState(A4_PITCH, KeyState::None);
        expectPlaybackLayer(A4_PITCH, 0U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 1);

        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(REOPEN_POSITION), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { A4_PITCH }));
        enableTracking();
        expectPlaybackLayer(A4_PITCH, 2U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 2);
    }
};
}

namespace {
class CurrentNotationSwitchRefreshesAndDisconnectsOldSoloMuteState final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        enableTracking();
        state().m_playbackState->setPosition(1.0);
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), _))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);

        auto const replacementSoloMuteState = std::make_shared<NotationSoloMuteStateFake>();
        auto const replacementInteraction = std::make_shared<NiceMock<NotationInteractionMock> >();
        auto const replacementMidiInput = std::make_shared<NotationMidiInputFake>();
        auto const replacementNotation = std::make_shared<NiceMock<NotationMock> >();
        ON_CALL(*replacementNotation, soloMuteState()).WillByDefault(Return(replacementSoloMuteState));
        ON_CALL(*replacementNotation, interaction()).WillByDefault(Return(replacementInteraction));
        ON_CALL(*replacementNotation, midiInput()).WillByDefault(Return(replacementMidiInput));

        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { F4_PITCH }));
        state().m_globalContext->setCurrentNotation(replacementNotation);

        expectKeyState(MIDDLE_C_PITCH, KeyState::None);
        expectPlaybackLayer(MIDDLE_C_PITCH, 0U);
        expectPlaybackLayer(F4_PITCH, 2U);

        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _)).Times(0);
        state().m_soloMuteState->setTrackSoloMuteState(*state().m_audibleTracks.cbegin(), makeSoloMuteState(true, false));

        testing::Mock::VerifyAndClearExpectations(state().m_notationPlayback.get());
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { A4_PITCH }));
        replacementSoloMuteState->setTrackSoloMuteState(*state().m_audibleTracks.cbegin(), makeSoloMuteState(false, true));

        expectKeyState(F4_PITCH, KeyState::None);
        expectPlaybackLayer(F4_PITCH, 0U);
        expectPlaybackLayer(A4_PITCH, 2U);
    }
};
}

namespace {
class MasterNotationSwitchAndMissingMasterRefreshPlayback final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        enableTracking();
        state().m_playbackState->setPosition(1.0);
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), _))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);

        auto const replacementPlayback = std::make_shared<NiceMock<NotationPlaybackMock> >();
        ON_CALL(*replacementPlayback, playbackTrackLayers(_)).WillByDefault(Return(
                                                                                std::vector<engraving::InstrumentTrackIdSet> {
                    state().m_audibleTracks, }));
        auto const replacementMaster = std::make_shared<NiceMock<MasterNotationMock> >();
        ON_CALL(*replacementMaster, playback()).WillByDefault(Return(replacementPlayback));
        EXPECT_CALL(*replacementPlayback, activePlaybackPitches(audio::secs_t(1.0), state().m_audibleTracks))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { F4_PITCH }));

        state().m_globalContext->setCurrentMasterNotation(replacementMaster);
        expectKeyState(MIDDLE_C_PITCH, KeyState::None);
        expectPlaybackLayer(MIDDLE_C_PITCH, 0U);
        expectPlaybackLayer(F4_PITCH, 2U);

        state().m_globalContext->setCurrentMasterNotation(nullptr);
        expectKeyState(F4_PITCH, KeyState::None);
        expectPlaybackLayer(F4_PITCH, 0U);
    }
};
}

namespace {
class DestructionDisconnectsPlaybackSubscriptions final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        constexpr double POST_DESTRUCTION_POSITION = 10.0;
        state().m_controller->keyStatesChanged().disconnect(&state().receiver);
        state().m_controller.reset();

        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        state().m_playbackState->setPosition(POST_DESTRUCTION_POSITION);
        SUCCEED();
    }
};
}

namespace {
class StaffWinsOverChordsAndChordOnlyKeyKeepsChordLayer final : public ::testing::Test
{
    void TestBody() override
    {
        const auto keys = resolvePianoKeyLayers({ {}, { MIDDLE_C_PITCH }, { 62 }, { MIDDLE_C_PITCH, E4_PITCH } });
        EXPECT_EQ(keys.at(MIDDLE_C_PITCH), 2U);
        EXPECT_EQ(keys.at(62), 3U);
        EXPECT_EQ(keys.at(E4_PITCH), 4U);
        EXPECT_EQ(keys.at(F4_PITCH), 0U);
    }
};
}

namespace {
class LiveWinsOverEveryScoreLayer final : public ::testing::Test
{
    void TestBody() override
    {
        const auto keys = resolvePianoKeyLayers({ { MIDDLE_C_PITCH, 62, E4_PITCH }, { MIDDLE_C_PITCH }, { 62 },
                                                    { MIDDLE_C_PITCH, 62, E4_PITCH }, });
        EXPECT_EQ(keys.at(MIDDLE_C_PITCH), 1U);
        EXPECT_EQ(keys.at(62), 1U);
        EXPECT_EQ(keys.at(E4_PITCH), 1U);
    }
};
}

namespace {
class EmptyLayersKeepIndicesAndPaletteWraps final : public ::testing::Test
{
    void TestBody() override
    {
        const auto keys = resolvePianoKeyLayers({ {}, {}, {}, {}, {}, {}, { 61 }, { 63 } });
        EXPECT_EQ(keys.at(61), 7U);
        EXPECT_EQ(keys.at(63), 8U);
        EXPECT_EQ(pianoKeyLayerColorIndex(1), 0U);
        EXPECT_EQ(pianoKeyLayerColorIndex(6), 5U);
        EXPECT_EQ(pianoKeyLayerColorIndex(7), 0U);
        EXPECT_EQ(pianoKeyLayerColorIndex(8), 1U);
    }
};
}

namespace {
class QueriesEachNonemptyLayerAndRecolorsHeldPitch final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        constexpr double LAYER_QUERY_POSITION = 2.0;
        const engraving::InstrumentTrackIdSet staff = { makeTrackId(1, u"piano") };
        const engraving::InstrumentTrackIdSet chords = { makeTrackId(1, u"chord-symbols") };
        ON_CALL(*state().m_notationPlayback, playbackTrackLayers(_)).WillByDefault(Return(
                                                                                       std::vector<engraving::InstrumentTrackIdSet> { staff,
                                                                                                                                      {},
                                                                                                                                      chords, }));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), staff))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH }));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(1.0), chords))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH, E4_PITCH }));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(_, engraving::InstrumentTrackIdSet {})).Times(0);
        enableTracking();
        state().m_playbackState->setPosition(1.0);
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        expectPlaybackLayer(MIDDLE_C_PITCH, 2U);
        expectPlaybackLayer(E4_PITCH, 4U);
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(LAYER_QUERY_POSITION), staff))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> {}));
        EXPECT_CALL(*state().m_notationPlayback, activePlaybackPitches(audio::secs_t(LAYER_QUERY_POSITION), chords))
        .WillOnce(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH, E4_PITCH }));
        state().m_playbackState->setPosition(LAYER_QUERY_POSITION);
        expectPlaybackLayer(MIDDLE_C_PITCH, 4U);
        EXPECT_EQ(state().m_keyStatesChangedCount, 2);
    }
};
}

namespace {
class MidiAndPanelOverridePlaybackUntilReleased final : public PianoKeyboardControllerTests
{
    void TestBody() override
    {
        ON_CALL(*state().m_notationPlayback, activePlaybackPitches(_, _))
        .WillByDefault(Return(std::vector<muse::midi::note_idx_t> { MIDDLE_C_PITCH, E4_PITCH }));
        enableTracking();
        state().m_playbackState->setStatus(audio::PlaybackStatus::Running);
        muse::midi::Event event;
        event.setMessageType(muse::midi::Event::MessageType::ChannelVoice10);
        event.setOpcode(muse::midi::Event::Opcode::NoteOn);
        event.setNote(MIDDLE_C_PITCH);
        event.setVelocity7(LIVE_NOTE_VELOCITY);
        state().m_midiInput->onMidiEventReceived(event);
        expectPlaybackLayer(MIDDLE_C_PITCH, 1U);
        expectPlaybackLayer(E4_PITCH, 2U);
        event.setChannel(1);
        state().m_midiInput->onMidiEventReceived(event);
        event.setChannel(0);
        event.setVelocity7(0);
        state().m_midiInput->onMidiEventReceived(event);
        expectPlaybackLayer(MIDDLE_C_PITCH, 1U);
        event.setChannel(1);
        event.setOpcode(muse::midi::Event::Opcode::NoteOff);
        state().m_midiInput->onMidiEventReceived(event);
        expectPlaybackLayer(MIDDLE_C_PITCH, 2U);
        state().m_controller->setPressedKey(E4_PITCH);
        expectPlaybackLayer(E4_PITCH, 1U);
        state().m_controller->setPressedKey(std::nullopt);
        expectPlaybackLayer(E4_PITCH, 2U);
    }
};
}
}

void muse::testregistry::registerTests()
{
    ::testing::RegisterTest("PianoKeyboardControllerTests", "RunningQueriesImmediatelyAndUsesAudibleTracks", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<RunningQueriesImmediatelyAndUsesAudibleTracks, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "CountInWaitsForFirstDifferentPosition", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<CountInWaitsForFirstDifferentPosition, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "ResumeFromPauseWaitsForCountInAgain", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<ResumeFromPauseWaitsForCountInAgain, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "PositionChangesAreIgnoredUnlessRunningAndSameKeysDoNotNotify", nullptr,
                            nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<PositionChangesAreIgnoredUnlessRunningAndSameKeysDoNotNotify,
                                                           PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "PositionChangesReuseCachedAudibleTracks", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<PositionChangesReuseCachedAudibleTracks, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "PlaybackTrackChangesInvalidateAudibleTracksCache", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<PlaybackTrackChangesInvalidateAudibleTracksCache, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "PauseStopAndResumePreservePressedKey", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<PauseStopAndResumePreservePressedKey, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "StoppedLiveMidiUsesOwnerLayerAndNotifies", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<StoppedLiveMidiUsesOwnerLayerAndNotifies, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "StoppedSelectionWithoutStaffUsesStaffOneLayerForWholeChord", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<StoppedSelectionWithoutStaffUsesStaffOneLayerForWholeChord,
                                                           PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "StoppedMidiInputNotesUseOwnerLayerForWholeChord", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<StoppedMidiInputNotesUseOwnerLayerForWholeChord, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "PlaybackPreservesSelectionAndMidiStates", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<PlaybackPreservesSelectionAndMidiStates, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "SeekReplacesPlaybackKeys", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<SeekReplacesPlaybackKeys, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "AudibleTracksChangeRefreshesAtSamePosition", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<AudibleTracksChangeRefreshesAtSamePosition, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "ChordSymbolsConfigurationChangeRefreshesAtSamePosition", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<ChordSymbolsConfigurationChangeRefreshesAtSamePosition,
                                                           PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "SelectionChangeRefreshesRangePlaybackAtSamePosition", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<SelectionChangeRefreshesRangePlaybackAtSamePosition,
                                                           PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "DisabledTrackingDoesNotQueryOrNotifyAndReopenRefreshes", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<DisabledTrackingDoesNotQueryOrNotifyAndReopenRefreshes,
                                                           PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "CurrentNotationSwitchRefreshesAndDisconnectsOldSoloMuteState", nullptr,
                            nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<CurrentNotationSwitchRefreshesAndDisconnectsOldSoloMuteState,
                                                           PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "MasterNotationSwitchAndMissingMasterRefreshPlayback", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<MasterNotationSwitchAndMissingMasterRefreshPlayback,
                                                           PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "DestructionDisconnectsPlaybackSubscriptions", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<DestructionDisconnectsPlaybackSubscriptions, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyLayersTests", "StaffWinsOverChordsAndChordOnlyKeyKeepsChordLayer", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<StaffWinsOverChordsAndChordOnlyKeyKeepsChordLayer, ::testing::Test>);
    ::testing::RegisterTest("PianoKeyLayersTests", "LiveWinsOverEveryScoreLayer", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<LiveWinsOverEveryScoreLayer, ::testing::Test>);
    ::testing::RegisterTest("PianoKeyLayersTests", "EmptyLayersKeepIndicesAndPaletteWraps", nullptr, nullptr,
                            __FILE__, __LINE__, muse::testregistry::createCase<EmptyLayersKeepIndicesAndPaletteWraps, ::testing::Test>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "QueriesEachNonemptyLayerAndRecolorsHeldPitch", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<QueriesEachNonemptyLayerAndRecolorsHeldPitch, PianoKeyboardControllerTests>);
    ::testing::RegisterTest("PianoKeyboardControllerTests", "MidiAndPanelOverridePlaybackUntilReleased", nullptr, nullptr,
                            __FILE__, __LINE__,
                            muse::testregistry::createCase<MidiAndPanelOverridePlaybackUntilReleased, PianoKeyboardControllerTests>);
}
