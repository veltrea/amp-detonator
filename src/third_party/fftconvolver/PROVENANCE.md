# Where these files come from

- Upstream: https://github.com/HiFi-LoFi/FFTConvolver
- Commit: f2cdeb04c42141d2caec19ca4f137398b2a76b85 (2017-03-31)
- Licence: MIT, (c) 2017 HiFi-LoFi. See COPYING.txt in this folder.
- AudioFFT.cpp contains the Ooura FFT (General Purpose FFT Package by Takuya Ooura),
  which its author lets anyone use, copy, modify and distribute.
- Changes by veltrea (2026-12-02): FFTConvolver.h / FFTConvolver.cpp gained
  `clearState()`, which clears the audio history but keeps the impulse response,
  without allocating. (`reset()` in the original discards the impulse response.)
  Nothing else was changed.
