#include "dsp/OutputFir.h"

#if defined(_M_X64)
#include <intrin.h>
#endif

namespace cs01::detail {
#if defined(_M_X64) || (defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)))
float outputFirAvx2(const double* weights, const float* history, int taps, int cursor);

namespace {
bool supportsAvx2() {
#if defined(_M_X64)
    int registers[4];
    __cpuid(registers, 0);
    if (registers[0] < 7)
        return false;
    __cpuid(registers, 1);
    constexpr int avxAndOsxsave = (1 << 28) | (1 << 27);
    if ((registers[2] & avxAndOsxsave) != avxAndOsxsave || (_xgetbv(0) & 0x6) != 0x6)
        return false;
    __cpuidex(registers, 7, 0);
    return (registers[1] & (1 << 5)) != 0;
#else
    return __builtin_cpu_supports("avx2");
#endif
}
}  // namespace
#endif

OutputFirSelection selectOutputFir(OutputFir requested) {
#if defined(_M_X64) || (defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)))
    if (requested == OutputFir::Default || requested == OutputFir::Avx2) {
        static const bool available = supportsAvx2();
        if (available)
            return {outputFirAvx2, OutputFir::Avx2};
    }
#endif
    return selectOutputFir128(requested);
}
}  // namespace cs01::detail
