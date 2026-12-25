#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <vector>

namespace slopsmith {

// Streaming, causal windowed-sinc conversion for an extra capture callback.
// Configuration allocates once; process() maintains phase across device blocks.
class CaptureRateConverter
{
public:
    void prepare(int channels, double inputRate, double outputRate)
    {
        history.assign(channels, {});
        cursor = 0;
        next = 0.0;
        step = inputRate / outputRate;
        const double cutoff = 0.92 * std::min(1.0, 1.0 / step);
        for (int p = 0; p < phases; ++p)
        {
            double sum = 0.0;
            for (int tap = 0; tap < taps; ++tap)
            {
                const double distance = tap - delay + static_cast<double>(p) / phases;
                const double x = std::numbers::pi * cutoff * distance;
                const double window = 0.5 + 0.5 * std::cos(std::numbers::pi * distance / delay);
                const double weight = std::abs(distance) < delay
                    ? cutoff * window * (x == 0.0 ? 1.0 : std::sin(x) / x) : 0.0;
                coefficients[p][tap] = static_cast<float>(weight);
                sum += weight;
            }
            for (auto& coefficient : coefficients[p])
                coefficient = static_cast<float>(coefficient / sum);
        }
    }

    int outputCapacity(int inputFrames) const noexcept
    {
        return static_cast<int>(std::ceil(inputFrames / step)) + 2;
    }

    int process(const float* const* input, int inputChannels, int inputFrames,
                float* const* output) noexcept
    {
        int produced = 0;
        for (int i = 0; i < inputFrames; ++i)
        {
            for (int ch = 0; ch < static_cast<int>(history.size()); ++ch)
                history[ch][cursor] = ch < inputChannels && input[ch] ? input[ch][i] : 0.0f;

            while (next < 1.0)
            {
                const auto& weights = coefficients[static_cast<int>(next * phases)];
                for (int ch = 0; ch < static_cast<int>(history.size()); ++ch)
                {
                    float sample = 0.0f;
                    for (int tap = 0; tap < taps; ++tap)
                        sample += weights[tap] * history[ch][(cursor + taps - tap) % taps];
                    output[ch][produced] = sample;
                }
                ++produced;
                next += step;
            }

            next -= 1.0;
            cursor = (cursor + 1) % taps;
        }
        return produced;
    }

    static constexpr int delay = 24;

private:
    static constexpr int taps = 2 * delay + 1;
    static constexpr int phases = 128;
    std::array<std::array<float, taps>, phases> coefficients{};
    std::vector<std::array<float, taps>> history;
    int cursor = 0;
    double step = 1.0;
    double next = 0.0;
};
}
