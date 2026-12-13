#pragma once

#include <juce_dsp/juce_dsp.h>

class MultiChannelDelay {
public:
    MultiChannelDelay() = default;
    ~MultiChannelDelay() = default;

    void prepare(double sampleRate, int maxDelayTimeMs, int numChannels, int maxBlockSize);
    void setDelaySamples(const std::vector<float>& newDelays);
    void setDelayTimeMs(int channel, float delayTimeMs);
    void readSampleFrame(std::vector<float>& frame);
    void writeSampleFrame(const std::vector<float>& frame);

private:
    int numChannels = 1;
    double currentSampleRate = 44100.0;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;
    std::vector<float> delaySamples;

};