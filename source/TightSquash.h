#pragma once

#include <algorithm>
#include <cmath>

// Low-band RMS compressor using the time constants and control curve of
// OctoBASS Tight. State belongs to one channel. Amount is in percent.
class TightSquash {
public:
    void prepare(double rate) {
        const auto coefficient = [rate](double ms) {
            return static_cast<float>(-std::expm1(-1000.0 / (ms * rate)));
        };
        rmsStep = coefficient(10);
        attackStep = coefficient(1);
        fastRelease = coefficient(40);
        slowRelease = coefficient(150);
        reset();
    }

    void reset() {
        power = 0;
        reduction = 0;
    }

    void setAmount(float percent) {
        if (percent == amount) return;
        amount = percent;
        const float fraction = percent * 0.01f;
        threshold = -36 * fraction;
        knee = 3 * fraction;
        slope = 1 - 1 / (1 + 11 * fraction);
        if (percent == 0) reset();
    }

    void process(float* samples, int count) {
        if (amount <= 0) return;
        for (int i = 0; i < count; ++i) {
            const double input = samples[i];
            power += rmsStep * (input * input - power);
            const float over = static_cast<float>(10 * std::log10(std::max(1e-30, power))) - threshold;
            float target = 0;
            if (over >= knee * 0.5f)
                target = -slope * over;
            else if (over > -knee * 0.5f) {
                const float distance = over + knee * 0.5f;
                target = -slope * distance * distance / (2 * knee);
            }
            const float depth = std::min(1.f, -reduction / 20);
            const float release = fastRelease + depth * (slowRelease - fastRelease);
            reduction += (target < reduction ? attackStep : release) * (target - reduction);
            samples[i] *= std::pow(10.f, reduction / 20);
        }
    }

private:
    double power = 0;
    float reduction = 0;
    float amount = 0, threshold = 0, slope = 0, knee = 0;
    float rmsStep = 0, attackStep = 0, fastRelease = 0, slowRelease = 0;
};
