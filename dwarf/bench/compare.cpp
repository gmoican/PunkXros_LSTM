// Run on AArch64: compare <reference.lv2> <candidate.lv2> <blocks per trial>
#include <lv2/core/lv2.h>
#include <dlfcn.h>
#include <time.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

constexpr unsigned blockSize = 128;
using Block = std::array<float, blockSize>;

struct Effect {
    void* library;
    const LV2_Descriptor* descriptor;
    LV2_Handle instance;
    Block left{}, right{}, outL{}, outR{};
    float drive = 0.5f, mix = 100.f;
    bool stereo;

    explicit Effect(const std::string& path) {
        library = dlopen((path + "/punkxros.so").c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!library) throw std::runtime_error(dlerror());
        auto get = reinterpret_cast<LV2_Descriptor_Function>(dlsym(library, "lv2_descriptor"));
        if (!get) throw std::runtime_error("Missing lv2_descriptor");
        descriptor = get(0);
        stereo = std::string(descriptor->URI).find("stereo") != std::string::npos;
        instance = descriptor->instantiate(descriptor, 48000, path.c_str(), nullptr);
        if (!instance) throw std::runtime_error("Model load failed");
        connect(0, left.data()); connect(1, outL.data());
        connect(2, &drive); connect(4, &mix);
        if (stereo) { connect(9, right.data()); connect(10, outR.data()); }
    }
    void connect(unsigned port, float* value) { descriptor->connect_port(instance, port, value); }
    void reset() { descriptor->activate(instance); }
    void run(unsigned count = blockSize) { descriptor->run(instance, count); }
    ~Effect() { descriptor->cleanup(instance); dlclose(library); }
};

double cpuSeconds() {
    timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return t.tv_sec + 1e-9 * t.tv_nsec;
}

double timeBlocks(Effect& fx, int blocks) {
    fx.drive = 0.5f;
    fx.mix = 50;
    fx.reset();
    for (int i = 0; i < 32; ++i) fx.run();
    auto start = cpuSeconds();
    for (int i = 0; i < blocks; ++i) fx.run();
    return (cpuSeconds() - start) * 1e6 / blocks;
}

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    Effect reference(argv[1]), candidate(argv[2]);
    if (reference.stereo != candidate.stereo) return 2;
    const int blocks = std::atoi(argv[3]);
    if (blocks < 1) return 2;
    double error = 0, power = 0, peak = 0;
    for (int channelTest = 0; channelTest < 3; ++channelTest) {
        reference.reset(); candidate.reset();
        for (int block = 0; block < 360; ++block) {
            unsigned count = 1 + ((block * 73) % blockSize);
            reference.drive = candidate.drive = float((block / 23) % 5) / 4;
            for (unsigned i = 0; i < count; ++i) {
                unsigned n = block * blockSize + i;
                reference.left[i] = channelTest == 1 || block < 10 ? 0.f :
                    float(0.7 * std::sin(n * .013) + 0.2 * std::sin(n * .22));
                reference.right[i] = channelTest == 2 || block < 10 ? 0.f :
                    float(0.5 * std::cos(n * .023) - 0.3 * std::sin(n * .41));
            }
            candidate.left = reference.left; candidate.right = reference.right;
            reference.run(count); candidate.run(count);
            for (int ch = 0; ch < (reference.stereo ? 2 : 1); ++ch)
                for (unsigned i = 0; i < count; ++i) {
                    const double a = (ch ? reference.outR : reference.outL)[i];
                    const double b = (ch ? candidate.outR : candidate.outL)[i];
                    if (!std::isfinite(a) || !std::isfinite(b)) return 1;
                    error += (a-b)*(a-b); power += a*a;
                    peak = std::max(peak, std::abs(a-b));
                }
        }
    }
    if (!power) return 1;
    const double db = 10 * std::log10(error / power);
    std::printf("difference: %.2f dB relative RMS, %.8g peak\n", db, peak);
    if (db > -90 || peak > 0.0001) return 1;
    for (unsigned i = 0; i < blockSize; ++i) {
        reference.left[i] = candidate.left[i] = float(0.5 * std::sin(i * .05));
        reference.right[i] = candidate.right[i] = float(0.4 * std::cos(i * .11));
    }
    std::vector<double> oldTimes, newTimes;
    for (int i=0; i<5; ++i) {
        if (i%2) newTimes.push_back(timeBlocks(candidate, blocks));
        oldTimes.push_back(timeBlocks(reference, blocks));
        if (!(i%2)) newTimes.push_back(timeBlocks(candidate, blocks));
    }
    std::sort(oldTimes.begin(),oldTimes.end()); std::sort(newTimes.begin(),newTimes.end());
    std::printf("median CPU us per 128 frames: Eigen %.2f, NEON %.2f\n", oldTimes[2], newTimes[2]);
}
