# Candidate 3 — shared S11/S21 acquisition review
- Fixed complex gain calibration, 40 valid adjacent-gain observation pairs with alternate weak internal path, bounded retry. Only verified gain range is used; no invented gain coefficients. Hardware RF/ADC clipping and phase settling must still be validated.
- Gain tags latched when the individual reference, reflection, transmission and ECAL integrations complete. All channels use complex gain normalization. Minimum-gain THRU clipping does not invalidate S11.
- ADC DMA discard on hardware transitions; do not integrate samples buffered before the transition. Preserve configured switch wait; actual analog settling requires scope/device testing.
- Normalize ECAL to its own reference before averaging and apply it before queueing; no stale queued ECAL lookup. Complete, ordered valid standards only; singular SOL rejection.
- Read-only vendor diagnostics: write register 0xed (any value), receive little-endian magic RGD1 (0x31444752), highest valid gain, gain retries, four clip counts (reference/reflection/THRU/ECAL), and four complex compensation coefficients. No changes to standard USB packet format.
- Limitations: single calibration IF at DEFAULT_FREQ; 6 kHz IF gain response not independently characterized. Diagnostics and physical measurement remain pending.
