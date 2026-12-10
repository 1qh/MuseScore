#ifndef MUSE_AUDIO_SYNTH_SILENTSYNTH_H
#define MUSE_AUDIO_SYNTH_SILENTSYNTH_H

#include "async/channel.h"
#include "common/audiotypes.h"
#include "modularity/ioc.h"
#include "mpe/events.h"
#include "thirdparty/kors_modularity/modularity/context.h"
#include <array>
#include <string>
#include <cstdint>

#include "abstractsynthesizer.h"

namespace muse::audio::synth {
class SilentSynth : public AbstractSynthesizer
{
public:
    explicit SilentSynth(const modularity::ContextPtr& iocCtx);
    ~SilentSynth() noexcept override;
    SilentSynth(const SilentSynth& other) = delete;
    auto operator=(const SilentSynth& other) -> SilentSynth& = delete;
    SilentSynth(SilentSynth&& other) = delete;
    auto operator=(SilentSynth&& other) -> SilentSynth& = delete;

    auto name() const -> std::string override;
    auto type() const -> AudioSourceType override;
    auto isValid() const -> bool override;

    auto playbackData() const [[clang::lifetimebound]]->const mpe::PlaybackData& override;
    void flushSound() override;

    auto isActive() const -> bool override;
    void setIsActive(bool active) override;
    auto playbackPosition() const -> msecs_t override;
    void setPlaybackPosition(msecs_t position) override;

    void setOutputSpec(const OutputSpec& spec) override;
    auto audioChannelsCount() const -> unsigned int override;
    auto audioChannelsCountChanged() const -> async::Channel<unsigned int> override;
    auto process(float* buffer, samples_t samplesPerChannel) -> samples_t override;

protected:
    void setupSound([[maybe_unused]] const mpe::PlaybackSetupData& setupData) override {}
    void setupEvents(const mpe::PlaybackData& eventsData) override;

private:
    std::array<std::uint8_t, alignof(mpe::PlaybackData) - sizeof(bool)> m_activityState = {};
    mpe::PlaybackData m_playbackData;
    OutputSpec m_outputSpec;
    async::Channel<unsigned int> m_audioChannelsCountChanged;
    msecs_t m_playbackPosition = 0;
};
}

#endif
