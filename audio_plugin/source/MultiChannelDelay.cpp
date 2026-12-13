#include "include/MultiChannelDelay.h"
#include <algorithm>
#include <cmath>

void MultiChannelDelay::prepare(double sampleRate, int maxDelayTimeMs, int numChannels, int maxBlockSize) {
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    numChannels = std::max(1, numChannels);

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

