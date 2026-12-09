#include "dsp/OutputFir.h"

#if defined(_M_X64) || defined(__x86_64__)
#include <emmintrin.h>
#elif defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace cs01::detail {
namespace {
#if defined(_M_X64) || defined(__x86_64__)
constexpr auto implementation = OutputFir::Sse2;

struct Accumulator {
    __m128d low = _mm_setzero_pd();
    __m128d high = _mm_setzero_pd();

    void add(const double* weights, const float* samples) {
        const __m128 oldest = _mm_loadu_ps(samples);
        const __m128 newest = _mm_shuffle_ps(oldest, oldest, _MM_SHUFFLE(0, 1, 2, 3));
        const __m128d first = _mm_cvtps_pd(newest);
        const __m128d last = _mm_cvtps_pd(_mm_movehl_ps(newest, newest));
        low = _mm_add_pd(low, _mm_mul_pd(_mm_loadu_pd(weights), first));
        high = _mm_add_pd(high, _mm_mul_pd(_mm_loadu_pd(weights + 2), last));
    }

    void store(double* lanes) const {
        _mm_storeu_pd(lanes, low);
        _mm_storeu_pd(lanes + 2, high);
    }
};
#elif defined(__aarch64__) && defined(__ARM_NEON)
constexpr auto implementation = OutputFir::Neon;

struct Accumulator {
    float64x2_t low = vdupq_n_f64(0.0);
    float64x2_t high = vdupq_n_f64(0.0);

    void add(const double* weights, const float* samples) {
        const float32x4_t pairs = vrev64q_f32(vld1q_f32(samples));
        const float64x2_t first = vcvt_f64_f32(vget_high_f32(pairs));
        const float64x2_t last = vcvt_f64_f32(vget_low_f32(pairs));
        low = vaddq_f64(low, vmulq_f64(vld1q_f64(weights), first));
        high = vaddq_f64(high, vmulq_f64(vld1q_f64(weights + 2), last));
    }

    void store(double* lanes) const {
        vst1q_f64(lanes, low);
        vst1q_f64(lanes + 2, high);
    }
};
#endif

#if defined(_M_X64) || defined(__x86_64__) || (defined(__aarch64__) && defined(__ARM_NEON))
float outputFir128(const double* weights, const float* history, int taps, int cursor) {
    Accumulator accumulator;
    double tail = 0.0;
    int tap = 0;
    int index = cursor - 1;
    // Follow the AVX2 kernel's four-lane accumulation and keep loads inside each ring span.
    const int spanStarts[] = {0, cursor};
    for (const int first : spanStarts) {
        for (; index - first >= 3; index -= 4, tap += 4)
            accumulator.add(weights + tap, history + index - 3);
        for (; index >= first; --index)
            tail += weights[tap++] * history[index];
        index = taps - 1;
    }
    double lanes[4];
    accumulator.store(lanes);
    return static_cast<float>(tail + lanes[0] + lanes[1] + lanes[2] + lanes[3]);
}
#endif
}  // namespace

OutputFirSelection selectOutputFir128(OutputFir requested) {
#if defined(_M_X64) || defined(__x86_64__) || (defined(__aarch64__) && defined(__ARM_NEON))
    if (requested == OutputFir::Default || requested == implementation)
        return {outputFir128, implementation};
#else
    (void)requested;
#endif
    return {};
}
}  // namespace cs01::detail
