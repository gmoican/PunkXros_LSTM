#include "RTNeuralLSTM.h"
#include "TightSquash.h"
#include <lv2/core/lv2.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <memory>
#include <string>

namespace {
constexpr double pi = 3.14159265358979323846;
enum Port { Input, Output, Drive, Level, Mix, Mids, LowPass, HighPass, Enabled, Squash, Peak, Makeup, Count };

float gain(float db) { return std::pow(10.f, db / 20.f); }

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float tick(float x) {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void crossover(double hz, double rate, bool high) {
        const double k = std::tan(pi * hz / rate);
        const double norm = 1 / (1 + std::sqrt(2.) * k + k*k);
        b0 = (high ? 1 : k*k) * norm;
        b1 = (high ? -2 : 2) * b0;
        b2 = b0;
        a1 = 2 * (k*k - 1) * norm;
        a2 = (1 - std::sqrt(2.) * k + k*k) * norm;
    }
    void peak(float db, double rate) {
        const double w = 2 * pi * 500 / rate;
        const double alpha = std::sin(w) / (2 * 0.8);
        const double a = std::sqrt(gain(db));
        const double norm = 1 / (1 + alpha / a);
        b0 = (1 + alpha*a) * norm;
        b1 = a1 = -2 * std::cos(w) * norm;
        b2 = (1 - alpha*a) * norm;
        a2 = (1 - alpha/a) * norm;
    }
};

struct Pedal {
    explicit Pedal(double rate) : rate(rate),
        attack(std::exp(-2*pi*1000/(rate*30))),
        release(std::exp(-2*pi*1000/(rate*40))) { squash.prepare(rate); }
    double rate;
    float attack, release, envelope = 0;
    float* port[Count] {};
    TightSquash squash;
    RT_LSTM model;
    Biquad low, high, mid;
    std::array<float,256> driveBuffer, bassBuffer;
    float control(Port p, float fallback, float min, float max) const {
        return port[p] && std::isfinite(*port[p])
            ? std::max(min, std::min(max, *port[p])) : fallback;
    }
    void process(uint32_t n) {
        if (!n) return;
        auto* in = port[Input];
        auto* out = port[Output];
        if (control(Enabled, 1, 0, 1) < 0.5f) {
            if (in != out) std::copy_n(in, n, out);
            return;
        }
        low.crossover(control(LowPass,275,50,500),rate,false);
        high.crossover(control(HighPass,550,100,1000),rate,true);
        mid.peak(control(Mids,0,-10,10),rate);
        const float drive = control(Drive,0.5f,0,1);
        squash.setAmount(control(Squash, 0, 0, 100));
        const float initialDrive = model.previousDrive;
        const float mix = control(Mix,50,0,100) / 50;
        const float highGain = std::min(1.f,mix);
        const float lowGain = std::min(1.f,2-mix);
        const float peakAmount = control(Peak, 50, 0, 100);
        const float makeup = gain(control(Makeup, 0, -36, 36));
        const float level = gain(control(Level,0,-18,18));
        const float threshold = gain(-0.48f * peakAmount);
        for (uint32_t pos=0; pos<n;) {
            const auto count = std::min<uint32_t>(driveBuffer.size(), n-pos);
            for (uint32_t i=0; i<count; ++i) {
                const float sample = in[pos+i];
                driveBuffer[i] = high.tick(sample);
                const float dry = low.tick(sample);
                const float peak = std::abs(dry);
                envelope = peak + (peak > envelope ? attack : release) * (envelope-peak);
                const float reduction = envelope > threshold ? std::pow(envelope/threshold,-0.75f) : 1.f;
                bassBuffer[i] = peakAmount > 0 ? dry * (0.1f + 0.9f * reduction) : dry;
            }
            squash.process(bassBuffer.data(), count);
            const float target = pos+count == n ? drive : initialDrive+(drive-initialDrive)*((pos+count)/float(n));
            model.process(driveBuffer.data(),driveBuffer.data(),target,count);
            for (uint32_t i=0; i<count; ++i)
                out[pos+i] = level * mid.tick(highGain*driveBuffer[i] + lowGain*makeup*bassBuffer[i]);
            pos += count;
        }
    }
};

struct Instance {
    explicit Instance(double rate) : left(rate)
#if PUNKXROS_STEREO
        , right(rate)
#endif
    {}
    Pedal left;
#if PUNKXROS_STEREO
    Pedal right;
#endif
};

LV2_Handle instantiate(const LV2_Descriptor*, double rate, const char* path, const LV2_Feature* const*) {
    try {
        if (!(rate > 2000)) return nullptr;
        std::unique_ptr<Instance> pedal(new Instance(rate));
        std::ifstream file(std::string(path) + "/b3k_model.json");
        if (!file) return nullptr;
        const auto weights = nlohmann::json::parse(file);
        pedal->left.model.load_json(weights);
#if PUNKXROS_STEREO
        pedal->right.model.load_json(weights);
#endif
        return pedal.release();
    } catch (...) { return nullptr; }
}
void connect(LV2_Handle h, uint32_t port, void* data) {
    auto& p = *static_cast<Instance*>(h);
    auto* buffer = static_cast<float*>(data);
    if (port < Squash) p.left.port[port] = buffer;
#if PUNKXROS_STEREO
    if (port == 9) p.right.port[Input] = buffer;
    if (port == 10) p.right.port[Output] = buffer;
    if (port >= Drive && port <= Enabled) p.right.port[port] = buffer;
    if (port >= Squash + 2 && port < Count + 2) p.left.port[port - 2] = p.right.port[port - 2] = buffer;
#else
    if (port >= Squash && port < Count) p.left.port[port] = buffer;
#endif
}
void reset(Pedal& p) {
    p.squash.reset();
    p.model.reset();
    p.model.previousDrive = 0.5f;
    p.low = {}; p.high = {}; p.mid = {}; p.envelope = 0;
}
void activate(LV2_Handle h) {
    auto& p = *static_cast<Instance*>(h);
    reset(p.left);
#if PUNKXROS_STEREO
    reset(p.right);
#endif
}
void run(LV2_Handle h, uint32_t n) {
    auto& p = *static_cast<Instance*>(h);
#if PUNKXROS_STEREO
    // A host can reuse either input buffer for either output.
    if (p.left.port[Output] == p.right.port[Input]) {
        if (p.right.port[Output] == p.left.port[Input]) {
            std::swap(p.left.port[Output], p.right.port[Output]);
            p.left.process(n);
            p.right.process(n);
            std::swap_ranges(p.left.port[Output], p.left.port[Output] + n, p.right.port[Output]);
            std::swap(p.left.port[Output], p.right.port[Output]);
        } else {
            p.right.process(n);
            p.left.process(n);
        }
        return;
    }
#endif
    p.left.process(n);
#if PUNKXROS_STEREO
    p.right.process(n);
#endif
}
void cleanup(LV2_Handle h) { delete static_cast<Instance*>(h); }
const LV2_Descriptor descriptor = {
#if PUNKXROS_STEREO
    "urn:punkxros:lv2:b3k-stereo",
#else
    "urn:punkxros:lv2:b3k-mono",
#endif
    instantiate, connect, activate, run, nullptr, cleanup, nullptr
};
}
LV2_SYMBOL_EXPORT const LV2_Descriptor* lv2_descriptor(uint32_t index) {
    return index == 0 ? &descriptor : nullptr;
}
