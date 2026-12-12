# Upstream PR screenshot preview

Actual 320 × 480 framebuffer output from tools/emu/emu_dt.py running the ARM firmware of V2-0.6-bilingual.2 (922e81f87fb8317a43e1032a3ad21558392920d8).
Hardware-facing LCD, flash and RF operations are emulated. No live RF measurement or device photograph is represented.

| English main menu | Simplified Chinese main menu |
| --- | --- |
| ![English main menu](main-en.png) | ![Chinese main menu](main-zh.png) |

| English settings | Simplified Chinese settings |
| --- | --- |
| ![English settings](settings-en.png) | ![Chinese settings](settings-zh.png) |

| Antenna Check (no live RF) | Tune Mode (no live RF) |
| --- | --- |
| ![Antenna Check](antenna-check-zh.png) | ![Tune Mode](tune-zh.png) |

| Calibration (current band selected) | Advanced |
| --- | --- |
| ![Calibration](calibration-zh.png) | ![Advanced](advanced-zh.png) |

### HF calibration step

![HF calibration step](calibration-step-zh.png)

## Native LCD regression screenshots

The main/settings and native LCD screenshots are from the fixed ARM firmware (2e3c852, CI 48932284167). Other portrait screens are from the preceding terminology revision; their renderer and catalog are unchanged.

| DFU (Chinese) | Touch calibration (Chinese, landscape) |
| --- | --- |
| ![DFU](native/dfu-zh.png) | ![Touch calibration](native/touch-1-zh.png) |

![Touch retry](native/touch-retry-zh.png)

See native/ for all three touch prompts, retry, DFU and English counterparts. All native Chinese glyph tiles passed independent pixel comparison.
