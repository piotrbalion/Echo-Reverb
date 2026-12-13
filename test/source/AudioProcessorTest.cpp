#include <audio_plugin/audio_plugin.h>
#include <gtest/gtest.h>

namespace audio_plugin {
TEST(AudioProcessor, Foo) {
  PluginProcessor processor{};
}

TEST(MultiChannelDelay, DelaysEachChannelIndependently) {
  MultiChannelDelay delay;
  delay.prepare(1000.0, 10, 2, 8);
  delay.setDelaySamples({2.0f, 4.0f});

  std::vector<float> output(2, 0.0f);
  std::vector<float> input(2, 0.0f);
  std::vector<std::vector<float>> captured(6, std::vector<float>(2, 0.0f));

  for (size_t sample = 0; sample < captured.size(); ++sample) {
    delay.readSampleFrame(output);
    captured[sample] = output;

    input[0] = sample == 0 ? 1.0f : 0.0f;
    input[1] = sample == 0 ? 1.0f : 0.0f;
    delay.writeSampleFrame(input);
  }

  EXPECT_FLOAT_EQ(captured[2][0], 1.0f);
  EXPECT_FLOAT_EQ(captured[2][1], 0.0f);
  EXPECT_FLOAT_EQ(captured[4][0], 0.0f);
  EXPECT_FLOAT_EQ(captured[4][1], 1.0f);
}
}  // namespace audio_plugin
