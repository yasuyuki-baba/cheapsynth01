#if defined(_M_X64) || (defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)))
#include <immintrin.h>

namespace cs01::detail {
#if defined(_MSC_VER)
__declspec(noinline)
#else
__attribute__((target("avx2")))
#endif
float outputFirAvx2(const double* weights, const float* history, int taps, int cursor) {
    __m256d accumulator = _mm256_setzero_pd();
    double tail = 0.0;
    int tap = 0;
    int index = cursor - 1;
    // Match the scalar traversal around the ring. Each vector load stays in one span.
    const int spanStarts[] = {0, cursor};
    for (const int first : spanStarts) {
        for (; index - first >= 3; index -= 4, tap += 4) {
            const __m128 oldestFirst = _mm_loadu_ps(history + index - 3);
            const __m128 newestFirst =
                _mm_shuffle_ps(oldestFirst, oldestFirst, _MM_SHUFFLE(0, 1, 2, 3));
            const __m256d products =
                _mm256_mul_pd(_mm256_loadu_pd(weights + tap), _mm256_cvtps_pd(newestFirst));
            accumulator = _mm256_add_pd(accumulator, products);
        }
        for (; index >= first; --index)
            tail += weights[tap++] * history[index];
        index = taps - 1;
    }
    alignas(32) double lanes[4];
    _mm256_store_pd(lanes, accumulator);
    return static_cast<float>(tail + lanes[0] + lanes[1] + lanes[2] + lanes[3]);
}
}  // namespace cs01::detail
#endif
