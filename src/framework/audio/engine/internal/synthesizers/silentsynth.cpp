#include "silentsynth.h"

#include <cstdint>
#include <exception>
#include <string>

#include "common/audiotypes.h"
#include "internal/synthesizers/abstractsynthesizer.h"
#include "modularity/ioc.h"
#include "mpe/events.h"

using namespace muse;
using namespace muse::audio;
using namespace muse::audio::synth;

SilentSynth::SilentSynth(const modularity::ContextPtr& iocCtx)
    : AbstractSynthesizer({}, iocCtx)
{
}

SilentSynth::~SilentSynth() noexcept
{
    try {
        m_playbackData.mainStream.disconnect(this);
    } catch (...) {
        std::terminate();
    }
}

auto SilentSynth::name() const -> std::string
{
    return "Silent";
}

auto SilentSynth::type() const -> AudioSourceType
{
    return AudioSourceType::Undefined;
}

auto SilentSynth::isValid() const -> bool
{
    return true;
}

void SilentSynth::setupEvents(const mpe::PlaybackData& eventsData)
{
    m_playbackData.mainStream.disconnect(this);
    m_playbackData = eventsData;
    m_playbackData.mainStream.onReceive(this, [this](const mpe::PlaybackEventsMap& events,
                                                     const mpe::DynamicLevelLayers& dynamics) -> void {
        m_playbackData.originEvents = events;
        m_playbackData.dynamics = dynamics;
    });
}

auto SilentSynth::playbackData() const -> const mpe::PlaybackData
&
{
    return m_playbackData;
}

void SilentSynth::flushSound()
{
}

auto SilentSynth::isActive() const -> bool
{
    return m_activityState.front() != 0;
}

void SilentSynth::setIsActive(bool active)
{
    m_activityState.front() = static_cast<std::uint8_t>(active);
}

auto SilentSynth::playbackPosition() const -> msecs_t
{
    return m_playbackPosition;
}

void SilentSynth::setPlaybackPosition(msecs_t position)
{
    m_playbackPosition = position;
}

void SilentSynth::setOutputSpec(const OutputSpec& spec)
{
    const unsigned int previousCount = audioChannelsCount();
    m_outputSpec = spec;
    if (previousCount != audioChannelsCount()) {
        m_audioChannelsCountChanged.send(audioChannelsCount());
    }
}

auto SilentSynth::audioChannelsCount() const -> unsigned int
{
    return m_outputSpec.audioChannelCount;
}

auto SilentSynth::audioChannelsCountChanged() const -> async::Channel<unsigned int>
{
    return m_audioChannelsCountChanged;
}

auto SilentSynth::process([[maybe_unused]] float* buffer, samples_t samplesPerChannel) -> samples_t
{
    if (m_activityState.front() != 0 && m_outputSpec.sampleRate > 0) {
        m_playbackPosition += samplesToMsecs(samplesPerChannel, m_outputSpec.sampleRate);
    }
    return 0;
}
