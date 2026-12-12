# Add English/Simplified Chinese localization with lossless font compression for SAA-2N

## Overview

This PR introduces English and Simplified Chinese localization for the SAA-2N port of DipStick, with runtime language selection and persistent language settings.

The goal is to improve accessibility for Chinese-speaking amateur radio operators while respecting the limited Flash and RAM available on the SAA-2N. After optimizing the existing font resources and implementing lossless compression for the Chinese glyphs, the resulting bilingual firmware is slightly smaller than the original English-only V2-0.6 release.

## Screenshots

The following screenshots are captured from the actual ARM firmware framebuffer (320 × 480 portrait and 480 × 320 landscape) using the repository's existing Unicorn emulator (`tools/emu/emu_dt.py`). They represent actual firmware rendering, not UI mockups or photographs of the physical device. Main/settings and native LCD screenshots are from the corrected build; other portrait screens are from the preceding terminology revision, whose catalog and ordinary renderer are unchanged. RF hardware is not emulated as a live measurement source, so measurement screens are intentionally shown without live readings or calibration.

| English main menu | Simplified Chinese main menu |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/main-en.png" alt="English main menu" width="240"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/main-zh.png" alt="Simplified Chinese main menu" width="240"> |

| English settings | Simplified Chinese settings |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/settings-en.png" alt="English settings" width="240"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/settings-zh.png" alt="Simplified Chinese settings" width="240"> |

<details>
<summary>Additional Chinese UI screenshots: Antenna Check, Tune Mode, Calibration and Advanced</summary>

| Antenna Check | Tune Mode |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/antenna-check-zh.png" alt="Chinese Antenna Check, no live RF" width="240"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/tune-zh.png" alt="Chinese Tune Mode, no live RF" width="240"> |

| Calibration (current band selected) | Advanced |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/calibration-zh.png" alt="Chinese calibration menu" width="240"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/advanced-zh.png" alt="Chinese advanced menu" width="240"> |

<img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/calibration-step-zh.png" alt="HF calibration step" width="240">

</details>

<details>
<summary>Native LCD screens: firmware update and touch calibration</summary>

| English DFU | Simplified Chinese DFU |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/native/dfu-en.png" width="240" alt="English DFU"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/native/dfu-zh.png" width="240" alt="Chinese DFU"> |

| Touch calibration | Retry after missed crosses |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/native/touch-1-zh.png" width="320" alt="Chinese touch calibration"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview/native/touch-retry-zh.png" width="320" alt="Chinese retry"> |

</details>

[Full-resolution screenshots and checksums](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/tree/9daaa635bcb627ae000d448994519fcfdb5b334d/doc/pr-preview) · [Native screenshot regression](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/actions/runs/48932284167)

## Changes

### Localization

- Added 327 translated UI strings, two intentionally untranslated HF calibration labels, and a subset of 412 Chinese glyphs.
- Added runtime English / Simplified Chinese language selection in Settings.
- Language preferences are retained across power cycles; English remains the default.
- Reviewed the Chinese RF terminology: standard Smith chart, resistance/reactance, marker, SWR minima, band limits, and calibration terminology. Retain the original HF calibration labels, use the Chinese equivalent of Current band, and translate SAA-2N-specific port instructions.
- Added mixed-language rendering, text measurement, alignment, and wrapping support, including native LCD screens for DFU and touch calibration.

### Font rendering

- Added a compact 14 × 14 monochrome Chinese bitmap font based on Noto Sans CJK SC.
- Improved small-font rendering to preserve fine strokes and avoid blurring on the physical LCD.
- Repacked ordinary Latin font bitmaps into a compact 1-bit representation.
- Retained the original antialiasing for oversized measurement digits and rating-star graphics.
- Native DFU and touch calibration now decode the compressed glyph records before rasterizing; all three prompts and the retry path are covered by pixel-exact ARM regression tests.

### Memory optimization

- Lossless row-dictionary compression and repeated-row encoding for Chinese glyphs, with grouped indexing for random access.
- Deduplication and suffix sharing for translated strings.
- Compact Latin glyph metrics without changing their original values.
- Reduced padding in translation lookup tables.

Chinese glyphs are decoded individually using a small stack-local buffer, avoiding a decompressed font cache in RAM.

### Additional fix

- Display out-of-range band-edge SWR values as a localized `HI` indication instead of an invalid large numerical value.

## Firmware size comparison

| Metric | Upstream V2-0.6 | Bilingual build |
|---|---:|---:|
| Firmware binary size | 174,632 B | 173,116 B |
| Available application Flash | 180,224 B | 180,224 B |
| Flash usage | 96.90% | 96.06% |
| Remaining application Flash | 5,592 B | 7,108 B |
| Supported UI languages | English | English / Simplified Chinese |

The resulting firmware is **1,516 bytes smaller than the published upstream V2-0.6 binary**, despite the additional localization functionality. Static RAM usage is 44,492 bytes, unchanged from the pre-compression bilingual build.

The upstream size comparison uses the published V2-0.6 release asset rather than an identical-toolchain rebuild.

## Compatibility

The existing RF measurement algorithms, bootloader location, application Flash boundaries, calibration partition layout, and calibration data format are unchanged. The language preference is stored using a previously unused configuration byte in the V2 port.

The implementation has been developed and tested for the SAA-2N hardware configuration (HW 2_2, 320 × 480 ST7796 display). Other hardware variants have not been validated.

## Validation

- ARM firmware compilation and application Flash capacity checks.
- Pixel-exact comparison of all 412 Chinese glyphs against an uncompressed reference generated from the reviewed catalog.
- Byte-for-byte comparison of all 329 catalog entries (including two English labels).
- Small-font rendering on light and dark backgrounds and LCD strip-rendering consistency tests.
- ARM Unicorn UI emulator tests, including language switching in both directions and preference restoration after simulated restart.
- Independent pixel comparison of the native Chinese DFU screen and all four touch calibration screens (three prompts plus retry), with corresponding English screens and LCD bounds checks.
- Physical SAA-2N testing of the bilingual and compressed versions, including iterative corrections based on device feedback. The operator also confirmed recovery from an interrupted firmware update. The native LCD fix has passed emulator regression tests; full physical retesting of this exact revision is not independently documented.

The reference generator is included in the test directory, so no fork-specific commit or external reference history is needed. A separate instrument-level RF regression and quantitative LCD refresh-performance benchmark have not been performed.

## Test firmware

[Corrected SAA-2N firmware (CI artifact, includes binary.bin)](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/actions/runs/48932284167/artifacts/16598279639) (173,116 bytes). GitHub sign-in may be required for artifact download.

[Native LCD regression and firmware build](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/actions/runs/48932284167) · [Self-contained upstream CI](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/actions/runs/48933107827)

## Font licensing

The Chinese font subset is derived from Noto Sans CJK SC, distributed under the SIL Open Font License 1.1. Font attribution and licensing information are documented in the repository.

## Closing remarks

Thank you for your work on DipStick and for making the SAA-2N port available to the amateur radio community.

I hope this contribution will make the firmware more accessible to Chinese-speaking users while remaining suitable for the resource-constrained hardware. Feedback and suggestions regarding the localization architecture, font compression, or coding style are very welcome. I would be happy to make further adjustments to better fit the upstream project.

73 de BG5JSU
