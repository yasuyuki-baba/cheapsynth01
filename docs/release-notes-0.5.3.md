# CheapSynth01 0.5.3

CheapSynth01 0.5.3 reduces CPU use during audio rendering and improves editor
behavior on Linux and macOS.

## Audio performance

- **Lower CPU use at the default 4x oversampling.** This release reduces repeated
  work in the oscillator, filters, amplifier, and audio callback. In a Linux
  x86-64 DSP-core benchmark at 48 kHz with 64-sample blocks, the median render
  time was 32–49% lower across 11 scenarios using the scalar FIR path. DAW
  performance varies with the host, hardware, and patch.
- **Automatic SIMD acceleration.** The oversampling filter selects AVX2 or SSE2
  on compatible x86-64 systems, NEON on supported Arm64 builds, and scalar
  processing on other targets. Peak and RMS metering also use SIMD where
  supported. All oversampling settings retain the same 16-sample latency. SIMD
  accumulation can produce last-bit rounding differences in rendered audio.

## Desktop fixes

- **Linux CLAP** supports floating editors in X11 hosts. The SDK update also
  improves editor resizing and preserves key releases during X11 auto-repeat.
- **macOS AUv2** scales the editor's fixed panel to fit host-initiated window
  resizes.

See the [installation instructions](https://github.com/yasuyuki-baba/cheapsynth01/blob/v0.5.3/INSTALL.md)
and [changes since 0.5.2](https://github.com/yasuyuki-baba/cheapsynth01/compare/v0.5.2...v0.5.3).
