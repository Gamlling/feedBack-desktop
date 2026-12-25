#include "../src/audio/engine/PackedStereoRing.h"
#include "../src/audio/engine/AsyncStereoResampler.h"
#include <cassert>
#include <iostream>
#include <numbers>

using Ring = slopsmith::PackedStereoRing<4096>;

// Simulated independent USB clocks, irregular callback sizes and low bass.
void simulate(double ppm, double tone, int outputBlock, int inputBlock = 256)
{
    Ring ring;
    slopsmith::AsyncStereoResampler resampler;
    const double inputClock = 44100.0 * (1.0 + ppm / 1e6);
    constexpr double outputClock = 48000;
    uint64_t written = 0;
    double inputTime = 0, outputTime = 0;
    float l[1024], r[1024];
    int lost = 0, crossings = 0;
    bool started = false;
    float previous = 0;
    double firstCross = -1, lastCross = -1;
    for (int tick = 0; outputTime < 120; ++tick)
    {
        if (inputTime <= outputTime)
        {
            // Alternating input block sizes also exercises bounded jitter.
            int n = (tick % 3 == 0) ? inputBlock / 2 : inputBlock;
            for (int i = 0; i < n; ++i)
            {
                float v = 0.3f * std::sin(2 * std::numbers::pi * tone * (written + i) / inputClock);
                ring.stageFrame(written + i, v, -v);
            }
            written += n;
            ring.writeIndex.store(written, std::memory_order_release);
            inputTime += n / inputClock;
        }
        else
        {
            int made = resampler.render(ring, l, r, outputBlock, 44100, outputClock, inputBlock);
            if (started && made < outputBlock) ++lost;
            if (made == outputBlock) started = true;
            for (int i = 0; i < made; ++i)
            {
                assert(std::isfinite(l[i]));
                assert(std::abs(l[i] + r[i]) < 1e-6); // stereo stays aligned
                assert(std::abs(l[i]) < 0.31);
                if (outputTime > 10 && previous < 0 && l[i] >= 0)
                {
                    double time = outputTime + i / outputClock;
                    if (firstCross < 0) firstCross = time;
                    lastCross = time;
                    ++crossings;
                }
                previous = l[i];
            }
            outputTime += outputBlock / outputClock;
            assert(ring.writeIndex.load() - ring.readIndex.load() < 4096);
        }
    }
    double measured = (crossings - 1) / (lastCross - firstCross);
    assert(lost == 0);
    assert(std::abs(measured - tone) / tone < 0.001);
    std::cout << "PASS drift=" << ppm << "ppm tone=" << tone
              << "Hz input=" << inputBlock << " output=" << outputBlock << " measured=" << measured << "Hz\n";
}

int main()
{
    simulate(0, 36.7081, 256);
    simulate(300, 41.2034, 480);
    simulate(-300, 440, 512);
    simulate(300, 36.7081, 160, 128);
    simulate(-300, 41.2034, 256, 128);
    simulate(300, 440, 160, 64);
    simulate(-300, 36.7081, 480, 64);
    // Underrun/reset recovery, including a producer reset below consumer index.
    Ring ring;
    slopsmith::AsyncStereoResampler resampler;
    float l[256], r[256];
    assert(resampler.render(ring, l, r, 256, 44100, 48000, 256) == 0);
    ring.readIndex.store(1000);
    assert(resampler.render(ring, l, r, 256, 44100, 48000, 256) == 0);
    assert(ring.readIndex.load() == 0);
    std::cout << "PASS underrun and producer-reset recovery\n";
}
