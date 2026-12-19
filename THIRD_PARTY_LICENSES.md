# Third-party components in Detonator

| Component | What it does here | Licence | Where |
|---|---|---|---|
| ToobAmp, (c) 2020-2023 Robin E. R. Davies | tube gain stages, tone stacks, noise gate, oversampling filters | MIT | `src/third_party/toobamp/` |
| FFTConvolver, (c) 2017 HiFi-LoFi | cabinet convolution | MIT | `src/third_party/fftconvolver/` |
| Ooura FFT, (c) Takuya Ooura (inside FFTConvolver's AudioFFT.cpp) | FFT | free use, copy, modification and distribution | `src/third_party/fftconvolver/AudioFFT.cpp` |
| Cabinet impulse responses by Kristoffer Ekstrand, Adventure Kid Research & Technology (as shipped with ToobAmp) | the 17 cabinet sounds | CC-BY-4.0 | `Content/cab/` |
| MPC Plugin SDK framework, (c) inMusic Brands | plugin wrapper, biquad, WAV loader | MIT | the SDK's `framework/` |

## Attribution for the impulse responses (CC-BY-4.0)

The files in `Content/cab/` (80s UK 001/002, 80s US 001/002, Modern UK 001/002,
Modern US 001-004, Radio 001, Speaker 001/002, Vintage UK 001/002, Vintage US 001/002)
are by Kristoffer Ekstrand, Adventure Kid Research & Technology,
<https://www.adventurekid.se/akrt/free-reverb-impulse-responses/>,
licensed under CC-BY-4.0 <https://creativecommons.org/licenses/by/4.0/>.
They are used unchanged as files; the plugin trims each to 2048 samples and
scales its level when it loads it. See `Content/cab/LICENSE.md`.

## Licence texts

- ToobAmp: `src/third_party/toobamp/LICENSE.md` (MIT; the file also lists ToobAmp's
  own third-party notices, which cover parts of ToobAmp that Detonator does not include).
- FFTConvolver: `src/third_party/fftconvolver/COPYING.txt` (MIT).
- Ooura FFT notice: "Copyright Takuya OOURA, 1996-2001. You may use, copy, modify and
  distribute this code for any purpose (include commercial use) and without fee.
  Please refer to this package when you modify this code."
  (<http://www.kurims.kyoto-u.ac.jp/~ooura/fft.html>; text checked against Gentoo's
  `licenses/FFT2D` on 2026-12-02. AudioFFT.cpp itself does not carry the notice.)
- CC-BY-4.0: <https://creativecommons.org/licenses/by/4.0/legalcode>
