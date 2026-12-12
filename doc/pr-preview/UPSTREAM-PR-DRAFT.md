# Add English/Simplified Chinese localization with lossless font compression for SAA-2N

## Overview

This PR introduces English and Simplified Chinese localization for the SAA-2N port of DipStick, with runtime language selection and persistent language settings.

The goal is to improve accessibility for Chinese-speaking amateur radio operators while respecting the limited Flash and RAM available on the SAA-2N. After optimizing the existing font resources and implementing lossless compression for the Chinese glyphs, the resulting bilingual firmware is slightly smaller than the original English-only V2-0.6 release.

## Screenshots

The following screenshots are captured from the actual ARM firmware framebuffer at its native 320 × 480 resolution using the repository's existing Unicorn emulator (`tools/emu/emu_dt.py`). They represent the released bilingual firmware, not UI mockups or photographs of the physical device. RF hardware is not emulated as a live measurement source, so measurement screens are intentionally shown without live readings or calibration.

| English main menu | Simplified Chinese main menu |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview/main-en.png" alt="English main menu" width="240"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview/main-zh.png" alt="Simplified Chinese main menu" width="240"> |

| English settings | Simplified Chinese settings |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview/settings-en.png" alt="English settings" width="240"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview/settings-zh.png" alt="Simplified Chinese settings" width="240"> |

<details>
<summary>Additional Chinese UI screenshots: Antenna Check, Tune Mode, Calibration and Advanced</summary>

| Antenna Check | Tune Mode |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview/antenna-check-zh.png" alt="Chinese Antenna Check, no live RF" width="240"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview/tune-zh.png" alt="Chinese Tune Mode, no live RF" width="240"> |

| Calibration (current band selected) | Advanced |
| --- | --- |
| <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview/calibration-zh.png" alt="Chinese calibration menu" width="240"> | <img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview/advanced-zh.png" alt="Chinese advanced menu" width="240"> |

<img src="https://raw.githubusercontent.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview/calibration-step-zh.png" alt="HF calibration step" width="240">

</details>

[Full-resolution screenshots and checksums](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/tree/88dac57fe53208da7866474c87440df36a1025d0/doc/pr-preview) · [Screenshot generation workflow](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/actions/runs/48930907580)

## Changes

### Localization

- Added 327 translated UI strings, two intentionally untranslated HF calibration labels, and a subset of 412 Chinese glyphs.
- Added runtime English / Simplified Chinese language selection in Settings.
- Language preferences are retained across power cycles; English remains the default.
- Reviewed the Chinese RF terminology: standard Smith chart, resistance/reactance, marker, SWR minima, band limits, and calibration terminology. Retain the original HF calibration labels, use the Chinese equivalent of Current band, and translate SAA-2N-specific port instructions.
- Added mixed-language rendering, text measurement, alignment, and wrapping support.

### Font rendering

- Added a compact 14 × 14 monochrome Chinese bitmap font based on Noto Sans CJK SC.
- Improved small-font rendering to preserve fine strokes and avoid blurring on the physical LCD.
- Repacked ordinary Latin font bitmaps into a compact 1-bit representation.
- Retained the original antialiasing for oversized measurement digits and rating-star graphics.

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
| Firmware binary size | 174,632 B | 173,180 B |
| Available application Flash | 180,224 B | 180,224 B |
| Flash usage | 96.90% | 96.09% |
| Remaining application Flash | 5,592 B | 7,044 B |
| Supported UI languages | English | English / Simplified Chinese |

The resulting firmware is **1,452 bytes smaller than the published upstream V2-0.6 binary**, despite the additional localization functionality. Static RAM usage is 44,492 bytes, unchanged from the pre-compression bilingual build.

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
- Physical SAA-2N testing of the previously released compressed version. The terminology-only revision is verified by host tests and the ARM emulator; physical retesting of this revision is pending.

A separate instrument-level RF regression and quantitative LCD refresh-performance benchmark have not been performed.

## Test firmware

[Released SAA-2N bilingual firmware](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/releases/tag/V2-0.6-bilingual.2) (173,180 bytes)

[CI validation](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/actions/runs/48930837437) · [Release build](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/actions/runs/48930907580)

## Font licensing

The Chinese font subset is derived from Noto Sans CJK SC, distributed under the SIL Open Font License 1.1. Font attribution and licensing information are documented in the repository.

## Closing remarks

Thank you for your work on DipStick and for making the SAA-2N port available to the amateur radio community.

I hope this contribution will make the firmware more accessible to Chinese-speaking users while remaining suitable for the resource-constrained hardware. Feedback and suggestions regarding the localization architecture, font compression, or coding style are very welcome. I would be happy to make further adjustments to better fit the upstream project.

73 de BG5JSU
