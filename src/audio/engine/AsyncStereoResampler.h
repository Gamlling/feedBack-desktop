#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace slopsmith {
// Output-thread-only state. No allocations or locks in render(). The nominal
// ratio converts sample rates; a bounded fill servo tracks independent clocks.
// Cubic interpolation serves the GP-50 output and extra-input monitor rings.
class AsyncStereoResampler
{
public:
    void reset() noexcept { phase = correction = 0.0; primed = false; }
    template <class Ring>
    int render(Ring& ring, float* left, float* right, int count,
               double inputRate, double outputRate, int inputBlock) noexcept
    {
        std::fill_n(left, count, 0.0f);
        std::fill_n(right, count, 0.0f);
        if (count <= 0 || !std::isfinite(inputRate) || !std::isfinite(outputRate)
            || inputRate <= 0 || outputRate <= 0) return 0;
        auto r = ring.readIndex.load(std::memory_order_relaxed);
        const auto w = ring.writeIndex.load(std::memory_order_acquire);
        const auto capacity = Ring::kMask + 1;
        if (w < r || w - r > capacity) {
            r = w > capacity ? w - capacity : 0;
            reset();
        }
        const double ratio = inputRate / outputRate;
        const auto block = static_cast<uint64_t>(std::max(inputBlock, 32));
        const auto target = std::min(capacity / 2,
            static_cast<uint64_t>(std::ceil(count * ratio)) + 2 * block + 8);
        auto available = w - r;
        if (!primed) {
            if (available < target) { ring.commitRead(r); return 0; }
            if (available > target) r = w - target;
            phase = correction = 0;
            primed = true;
            available = w - r;
        }
        // +/- 2000 ppm covers typical USB clock error without pitch modulation
        // from the callback-sized occupancy ripple. Smooth over ~0.5 seconds.
        const double error = (static_cast<double>(available) - target) / target;
        const double wanted = std::clamp(error * 0.002, -0.002, 0.002);
        correction += (1.0 - std::exp(-count / (outputRate * 0.5))) * (wanted - correction);
        const double step = ratio * (1.0 + correction);
        int produced = 0;
        for (; produced < count; ++produced) {
            if (w - r < 4) { primed = false; phase = 0; break; }
            float l[4], rr[4];
            for (int j = 0; j < 4; ++j) ring.readFrame(r + j, l[j], rr[j]);
            left[produced] = interpolate(l, phase);
            right[produced] = interpolate(rr, phase);
            phase += step;
            const auto used = static_cast<uint64_t>(phase);
            if (used > w - r) {
                r = w;
                primed = false;
                phase = 0;
                ++produced;
                break;
            }
            r += used;
            phase -= used;
        }
        ring.commitRead(r);
        return produced;
    }
private:
    static float interpolate(const float* p, double t) noexcept
    {
        // Four-point Lagrange, position between p[1] and p[2].
        return static_cast<float>(
            -p[0] * t * (t - 1) * (t - 2) / 6
            +p[1] * (t + 1) * (t - 1) * (t - 2) / 2
            -p[2] * (t + 1) * t * (t - 2) / 2
            +p[3] * (t + 1) * t * (t - 1) / 6);
    }
    double phase = 0, correction = 0;
    bool primed = false;
};
}
