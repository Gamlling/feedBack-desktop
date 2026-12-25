#include "../src/audio/engine/CaptureRateConverter.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>

using slopsmith::CaptureRateConverter;

static std::vector<float> convert(double frequency, int inputRate, int outputRate, int blockSize)
{
    CaptureRateConverter converter;
    converter.prepare(2, inputRate, outputRate);
    std::vector<float> input(blockSize);
    std::vector<float> left(converter.outputCapacity(blockSize)), right(left.size());
    std::vector<float> result;

    for (int position = 0; position < inputRate; position += blockSize)
    {
        const int count = std::min(blockSize, inputRate - position);
        for (int i = 0; i < count; ++i)
            input[i] = static_cast<float>(std::sin(2.0 * std::numbers::pi
                                                   * frequency * (position + i) / inputRate));
        const float* inputs[] = {input.data(), nullptr};
        float* outputs[] = {left.data(), right.data()};
        const int frames = converter.process(inputs, 2, count, outputs);
        assert(frames <= static_cast<int>(left.size()));
        assert(std::all_of(right.begin(), right.begin() + frames, [](float v) { return v == 0; }));
        result.insert(result.end(), left.begin(), left.begin() + frames);
    }

    assert(std::abs(static_cast<int>(result.size()) - outputRate) <= 1);
    return result;
}

static double rms(const std::vector<float>& audio)
{
    double sum = 0.0;
    for (size_t i = 100; i < audio.size(); ++i)
        sum += audio[i] * audio[i];
    return std::sqrt(sum / (audio.size() - 100));
}

int main()
{
    const auto irregular = convert(440, 48000, 44100, 127);
    const auto fixed = convert(440, 48000, 44100, 480);
    assert(irregular == fixed);
    assert(std::abs(rms(irregular) - std::sqrt(0.5)) < 0.004);
    int crossings = 0;
    for (size_t i = 101; i < irregular.size(); ++i)
        if (irregular[i - 1] < 0.0f && irregular[i] >= 0.0f) ++crossings;
    assert(std::abs(crossings - 440) <= 2);
    assert(rms(convert(23000, 48000, 44100, 480)) < 0.05);
    assert(std::abs(rms(convert(440, 44100, 48000, 128)) - std::sqrt(0.5)) < 0.004);
    std::cout << "Extra capture rate conversion passed\n";
}
