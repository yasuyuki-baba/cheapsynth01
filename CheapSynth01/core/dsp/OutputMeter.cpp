#include "dsp/OutputMeter.h"

#if defined(_M_X64) || defined(__x86_64__)
#include <emmintrin.h>
#elif defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace cs01::detail {
namespace {
#if defined(_M_X64) || defined(__x86_64__)
using MeterLanes = __m128;

MeterLanes zeroMeterLanes() {
    return _mm_setzero_ps();
}

MeterLanes loadSamples(const float* samples) {
    return _mm_loadu_ps(samples);
}

MeterLanes loadSamples(const double* samples) {
    return _mm_movelh_ps(_mm_cvtpd_ps(_mm_loadu_pd(samples)),
                         _mm_cvtpd_ps(_mm_loadu_pd(samples + 2)));
}

void accumulateFour(MeterLanes samples, MeterLanes& peak, double* powers) {
    const __m128i absolute = _mm_and_si128(_mm_castps_si128(samples), _mm_set1_epi32(0x7fffffff));
    const __m128i finite = _mm_cmpgt_epi32(_mm_set1_epi32(0x7f800000), absolute);
    const __m128 values = _mm_castsi128_ps(_mm_and_si128(absolute, finite));
    const __m128d first = _mm_cvtps_pd(values);
    const __m128d last = _mm_cvtps_pd(_mm_movehl_ps(values, values));
    peak = _mm_max_ps(peak, values);
    _mm_storeu_pd(powers, _mm_mul_pd(first, first));
    _mm_storeu_pd(powers + 2, _mm_mul_pd(last, last));
}

void storePeaks(float* magnitudes, MeterLanes lanes) {
    _mm_storeu_ps(magnitudes, lanes);
}
#elif defined(__aarch64__) && defined(__ARM_NEON)
using MeterLanes = float32x4_t;

MeterLanes zeroMeterLanes() {
    return vdupq_n_f32(0.0f);
}

MeterLanes loadSamples(const float* samples) {
    return vld1q_f32(samples);
}

MeterLanes loadSamples(const double* samples) {
    return vcombine_f32(vcvt_f32_f64(vld1q_f64(samples)), vcvt_f32_f64(vld1q_f64(samples + 2)));
}

void accumulateFour(MeterLanes samples, MeterLanes& peak, double* powers) {
    const uint32x4_t absolute = vandq_u32(vreinterpretq_u32_f32(samples), vdupq_n_u32(0x7fffffffu));
    const uint32x4_t finite = vcltq_u32(absolute, vdupq_n_u32(0x7f800000u));
    const float32x4_t values = vreinterpretq_f32_u32(vandq_u32(absolute, finite));
    const float64x2_t first = vcvt_f64_f32(vget_low_f32(values));
    const float64x2_t last = vcvt_f64_f32(vget_high_f32(values));
    peak = vmaxq_f32(peak, values);
    vst1q_f64(powers, vmulq_f64(first, first));
    vst1q_f64(powers + 2, vmulq_f64(last, last));
}

void storePeaks(float* magnitudes, MeterLanes lanes) {
    vst1q_f32(magnitudes, lanes);
}
#endif

template <typename Sample>
void accumulate(const Sample* samples, int frames, float& peak, double& squares) {
    int frame = 0;
#if defined(_M_X64) || defined(__x86_64__) || (defined(__aarch64__) && defined(__ARM_NEON))
    if (frames >= 4) {
        auto peaks = zeroMeterLanes();
        for (; frames - frame >= 4; frame += 4) {
            double powers[4];
            accumulateFour(loadSamples(samples + frame), peaks, powers);
            // Accumulate in sample order so RMS is independent of host block sizes.
            for (double power : powers)
                squares += power;
        }
        float magnitudes[4];
        storePeaks(magnitudes, peaks);
        for (float magnitude : magnitudes)
            peak = std::max(peak, magnitude);
    }
#endif
    for (; frame < frames; ++frame) {
        const float sample = static_cast<float>(samples[frame]);
        if (std::isfinite(sample)) {
            peak = std::max(peak, std::abs(sample));
            squares += double(sample) * sample;
        }
    }
}
}  // namespace

void accumulateMeterSamples(const float* samples, int frames, float& peak, double& squares) {
    accumulate(samples, frames, peak, squares);
}

void accumulateMeterSamples(const double* samples, int frames, float& peak, double& squares) {
    accumulate(samples, frames, peak, squares);
}
}  // namespace cs01::detail
