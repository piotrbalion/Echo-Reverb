#include <algorithm>
#include <cmath>

namespace audio_plugin {
PluginProcessor::PluginProcessor()
    : AudioProcessor(
          BusesProperties()
#if !JUCE_IS_MIDI_EFFECT
#if !JUCE_IS_SYNTH
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
      ) {
}

const juce::String PluginProcessor::getName() const {
  return "Echo Reverb";
}

bool PluginProcessor::acceptsMidi() const {
#if JUCE_NEEDS_MIDI_INPUT
  return true;
#else
  return false;
#endif
}

bool PluginProcessor::producesMidi() const {
#if JUCE_NEEDS_MIDI_OUTPUT
  return true;
#else
  return false;
#endif
}

bool PluginProcessor::isMidiEffect() const {
#if JUCE_IS_MIDI_EFFECT
  return true;
#else
  return false;
#endif
}

double PluginProcessor::getTailLengthSeconds() const {
  return 0.0;
}

int PluginProcessor::getNumPrograms() {
  return 1;  // NB: some hosts don't cope very well if you tell them there are 0
             // programs, so this should be at least 1, even if you're not
             // really implementing programs.
}

int PluginProcessor::getCurrentProgram() {
  return 0;
}

void PluginProcessor::setCurrentProgram(int index) {
  juce::ignoreUnused(index);
}

const juce::String PluginProcessor::getProgramName(int index) {
  juce::ignoreUnused(index);
  return {};
}

void PluginProcessor::changeProgramName(int index,
                                        const juce::String& newName) {
  juce::ignoreUnused(index, newName);
}

void PluginProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  juce::ignoreUnused(samplesPerBlock);

  const std::vector<float> delayTimes {400.0f, 800.0f};
  multiDelay.prepare(sampleRate, maxDelayTimeMs, numDelayChannels, samplesPerBlock);

  for (int ch = 0; ch < numDelayChannels; ++ch) {
      multiDelay.setDelayTimeMs(ch, delayTimes[ch]);
  }

  readFrame.resize(numDelayChannels, 0.0f);
  writeFrame.resize(numDelayChannels, 0.0f);

}

void PluginProcessor::releaseResources() {
  // When playback stops, you can use this as an opportunity to free up any
  // spare memory, etc.
}

bool PluginProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
#if JUCE_IS_MIDI_EFFECT
  juce::ignoreUnused(layouts);
  return true;
#else
  // This is the place where you check if the layout is supported.
  // In this template code we only support mono or stereo.
  // Some plugin hosts, such as certain GarageBand versions, will only
  // load plugins that support stereo bus layouts.
  if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
      layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
    return false;

  // This checks if the input layout matches the output layout
#if !JUCE_IS_SYNTH
  if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
    return false;
#endif

  return true;
#endif
}

void PluginProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
  juce::ignoreUnused(midiMessages);
  juce::ScopedNoDenormals noDenormals;

  const int totalNumInputChannels = getTotalNumInputChannels();
  const int totalNumOutputChannels = getTotalNumOutputChannels();
  const int numSamples = buffer.getNumSamples();

  // Clear any output channels that didn't contain input data, (because these
  // aren't guaranteed to be empty - they may contain garbage).

  for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i) {
    buffer.clear(i, 0, numSamples);
  }

  for(int sample = 0; sample < numSamples; ++sample) {
    multiDelay.readSampleFrame(readFrame);

    const float inL = buffer.getReadPointer(0)[sample];
    const float inR = buffer.getReadPointer(1)[sample];

    for(int ch = 0; ch < numDelayChannels; ++ch) {
      const float inSample = ((ch % 2) == 0) ? inL : inR; // Alternate between left and right input channels
      writeFrame[ch] = inSample + feedback * readFrame[ch]; // Add feedback from the delay line
    }

    multiDelay.writeSampleFrame(writeFrame);

    float wetL = 0.0f;
    float wetR = 0.0f;
    for(int ch = 0; ch < numDelayChannels; ++ch) {
      if((ch % 2) == 0) {
        wetL += readFrame[ch];
      } else {
        wetR += readFrame[ch];
      }
    }

    const float scale = 1.0f / static_cast<float> (numDelayChannels / 2); // Scale the wet signal to prevent clipping
    wetL *= scale;
    wetR *= scale;

    buffer.setSample(0, sample, inL * (1.0f - mix) + wetL * mix);
    buffer.setSample(1, sample, inR * (1.0f - mix) + wetR * mix);

  }

}

bool PluginProcessor::hasEditor() const {
  return true;  // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* PluginProcessor::createEditor() {
  return new PluginEditor(*this);
}

void PluginProcessor::getStateInformation(juce::MemoryBlock& destData) {
  // You should use this method to store your parameters in the memory block.
  // You could do that either as raw data, or use the XML or ValueTree classes
  // as intermediaries to make it easy to save and load complex data.
  juce::ignoreUnused(destData);
}

void PluginProcessor::setStateInformation(const void* data, int sizeInBytes) {
  // You should use this method to restore your parameters from this memory
  // block, whose contents will have been created by the getStateInformation()
  // call.
  juce::ignoreUnused(data, sizeInBytes);
}
}  // namespace audio_plugin

// This creates new instances of the plugin.
// This function definition must be in the global namespace.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new audio_plugin::PluginProcessor();
}
