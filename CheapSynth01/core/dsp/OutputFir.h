#pragma once

namespace cs01 {
enum class OutputFir { Default, Scalar, Avx2, Sse2, Neon };

namespace detail {
using OutputFirKernel = float (*)(const double* weights, const float* history, int taps,
                                  int cursor);

struct OutputFirSelection {
    OutputFirKernel kernel = nullptr;
    OutputFir implementation = OutputFir::Scalar;
};

OutputFirSelection selectOutputFir(OutputFir requested);
OutputFirSelection selectOutputFir128(OutputFir requested);
}  // namespace detail
}  // namespace cs01
