#pragma once

#include <RTNeural/RTNeural.h>
#include <arm_neon.h>

namespace dwarf_b3k {
// Accumulate a group of output rows in registers while streaming contiguous weights.
template<int Rows>
inline void project(const float (&weights)[34][Rows], const float* biasValues,
                    const float* input, const float* hidden, float* output) {
    constexpr int packets = Rows / 4;
    float32x4_t sum[packets];
    for (int k = 0; k < packets; ++k)
        sum[k] = vmulq_n_f32(vld1q_f32(weights[0] + 4*k), input[0]);
    for (int k = 0; k < packets; ++k)
        sum[k] = vfmaq_n_f32(sum[k], vld1q_f32(weights[1] + 4*k), input[1]);
    for (int i = 0; i < 32; ++i)
        for (int k = 0; k < packets; ++k)
            sum[k] = vfmaq_n_f32(sum[k], vld1q_f32(weights[i + 2] + 4*k), hidden[i]);
    for (int k = 0; k < packets; ++k)
        vst1q_f32(output + 4*k, vaddq_f32(sum[k], vld1q_f32(biasValues + 4*k)));
}
} // namespace dwarf_b3k

// Fixed dimensions and PyTorch gate order (input, forget, cell, output) of the
// bundled B3K model. Keep each tile contiguous while streaming its 34 columns.
class DwarfB3K {
public:
    void load(const nlohmann::json& weights) {
        const auto& state = weights.at("state_dict");
        const auto& input = state.at("rec.weight_ih_l0");
        const auto& hidden = state.at("rec.weight_hh_l0");
        const auto& inputBias = state.at("rec.bias_ih_l0");
        const auto& hiddenBias = state.at("rec.bias_hh_l0");
        for (int row = 0; row < 128; ++row) {
            const int tile = row / tileRows, lane = row % tileRows;
            for (int i = 0; i < 2; ++i)
                tiles[tile][i][lane] = input.at(row).at(i).get<float>();
            for (int i = 0; i < 32; ++i)
                tiles[tile][2 + i][lane] = hidden.at(row).at(i).get<float>();
            bias[tile][lane] = inputBias.at(row).get<float>() + hiddenBias.at(row).get<float>();
        }
        dense.setWeights(state.at("lin.weight").get<std::vector<std::vector<float>>>());
        const float outputBias = state.at("lin.bias").at(0).get<float>();
        dense.setBias(&outputBias);
    }

    void reset() {
        cell.setZero();
        hiddenState.setZero();
    }

    float forward(const float* input) {
        for (int tile = 0; tile < tileCount; ++tile)
            dwarf_b3k::project(tiles[tile], bias[tile], input, hiddenState.data(), gates.data() + tile * tileRows);

        using Maths = RTNeural::DefaultMathsProvider;
        cell.array() = Maths::sigmoid(gates.segment<32>(32)) * cell.array()
                     + Maths::sigmoid(gates.segment<32>(0)) * Maths::tanh(gates.segment<32>(64));
        hiddenState.array() = Maths::sigmoid(gates.segment<32>(96)) * Maths::tanh(cell);
        dense.forward(hiddenState);
        return dense.outs(0);
    }

private:
    using Vector = Eigen::Matrix<float, 32, 1>;
    static constexpr int tileRows = 64, tileCount = 128 / tileRows;
    alignas(16) float tiles[tileCount][34][tileRows], bias[tileCount][tileRows];
    Eigen::Matrix<float, 128, 1> gates;
    Vector cell = Vector::Zero(), hiddenState = Vector::Zero();
    RTNeural::DenseT<float, 32, 1> dense;
};
