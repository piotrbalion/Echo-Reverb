#include "include/MultiChannelDelay.h"
#include <algorithm>
#include <cmath>

void MultiChannelDelay::prepare(double sampleRate, int maxDelayTimeMs, int channelCount, int maxBlockSize) {
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    numChannels = std::max(1, channelCount);

    const int maxDelaySamples = std::max(1, static_cast<int>(std::ceil((maxDelayTimeMs / 1000.0) * currentSampleRate)) + 2);
    delayLine.setMaximumDelayInSamples(maxDelaySamples);

    juce::dsp::ProcessSpec spec {};
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, maxBlockSize));
    spec.numChannels = static_cast<juce::uint32>(numChannels);

    delayLine.prepare(spec);
    delayLine.reset();
    delaySamples.assign(static_cast<size_t>(numChannels), 1.0f);
    delayLine.setDelay(1.0f);
}

void MultiChannelDelay::setDelaySamples(const std::vector<float>& newDelays) {
    const float maxAllowed = static_cast<float>(delayLine.getMaximumDelayInSamples());
    const int count = std::min(numChannels, static_cast<int>(newDelays.size()));

    for (int ch = 0; ch < count; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        delaySamples[idx] = std::clamp(newDelays[idx], 0.0f, maxAllowed);
    }
}

void MultiChannelDelay::setDelayTimeMs(int channel, float delayTimeMs) {
    if (channel < 0 || channel >= numChannels) {
        return;
    }

    const float maxAllowed = static_cast<float>(delayLine.getMaximumDelayInSamples());
    const float delayInSamples = std::clamp((delayTimeMs / 1000.0f) * static_cast<float>(currentSampleRate), 0.0f, maxAllowed);
    delaySamples[static_cast<size_t>(channel)] = delayInSamples;
}

void MultiChannelDelay::readSampleFrame(std::vector<float>& frame) {
    if (frame.size() != static_cast<size_t>(numChannels)) {
        return;
    }

    for (int ch = 0; ch < numChannels; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        frame[idx] = delayLine.popSample(ch, delaySamples[idx], true);
    }
}

void MultiChannelDelay::writeSampleFrame(const std::vector<float>& frame) {
    if (frame.size() != static_cast<size_t>(numChannels)) {
        return;
    }

    for (int ch = 0; ch < numChannels; ++ch) {
        const size_t idx = static_cast<size_t>(ch);
        delayLine.pushSample(ch, frame[idx]);
    }
}