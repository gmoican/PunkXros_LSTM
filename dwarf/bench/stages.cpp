// Fixed-shape stage microbenchmarks. The end-to-end LV2 test is the decision metric.
#include "DwarfB3K.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <time.h>

template<class Function>
double nsPerSample(Function function) {
    std::array<double, 7> times;
    for (double& duration : times) {
        timespec start, stop;
        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &start);
        for (int i = 0; i < 8192; ++i) {
            asm volatile("" ::: "memory");
            function();
            asm volatile("" ::: "memory");
        }
        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &stop);
        duration = ((stop.tv_sec - start.tv_sec)*1e9 + stop.tv_nsec - start.tv_nsec) / 8192;
    }
    std::sort(times.begin(), times.end());
    return times[3];
}

template<int Rows>
double timeProjection(const Eigen::Matrix<float,128,35>& matrix, const Eigen::Matrix<float,35,1>& input) {
    alignas(16) float tiles[128/Rows][34][Rows], bias[128/Rows][Rows], out[128];
    for (int row = 0; row < 128; ++row) {
        for (int i = 0; i < 34; ++i) tiles[row/Rows][i][row%Rows] = matrix(row,i);
        bias[row/Rows][row%Rows] = matrix(row,34);
    }
    return nsPerSample([&] {
        for (int t = 0; t < 128/Rows; ++t)
            dwarf_b3k::project(tiles[t],bias[t],input.data(),input.data()+2,out+t*Rows);
        asm volatile("" : : "m"(out));
    });
}

int main() {
    Eigen::Matrix<float,128,35> matrix = Eigen::Matrix<float,128,35>::Random();
    Eigen::Matrix<float,35,1> input = Eigen::Matrix<float,35,1>::Random();
    input(34) = 1.f;
    Eigen::Matrix<float,128,1> gates;
    Eigen::Matrix<float,96,1> sigmoid;
    using V = Eigen::Matrix<float,32,1>;
    V candidate, state=V::Zero(), output, tanhState;
    using Maths = RTNeural::DefaultMathsProvider;
    double eigen = nsPerSample([&] { gates.noalias() = matrix * input; });
    double activation = nsPerSample([&] {
        sigmoid = Maths::sigmoid(gates.head<96>());
        candidate = Maths::tanh(gates.tail<32>());
        state.array() = sigmoid.head<32>().array()*state.array() + sigmoid.segment<32>(32).array()*candidate.array();
        tanhState = Maths::tanh(state);
        output.array() = sigmoid.tail<32>().array()*tanhState.array();
    });
    std::printf("ns/sample: Eigen matrix %.1f, Eigen gates+state %.1f (guard %.7f)\n",eigen,activation,output.sum());
    std::printf("NEON matrix ns/sample (16,32,64 rows): %.1f %.1f %.1f\n",
        timeProjection<16>(matrix,input),timeProjection<32>(matrix,input),timeProjection<64>(matrix,input));
}
