# Firmware emulator

Runs the real firmware image (`binary.bin` + `binary.elf`) on a PC in
[Unicorn](https://www.unicorn-engine.org/): DipStick's screens, the start-up
keys, the V2 bootloader, touch calibration, and (Plus4) the whole main loop
with a stand-in for the measurement code. No hardware needed.

```
python3 -m venv emu && emu/bin/pip install unicorn pillow pyelftools
emu/bin/python tools/emu/emu_dt.py binary.bin binary.elf out 'EXPECT:MAIN MENU,TAP:Settings,EXPECT:SETTINGS,SHOT:settings'
```

`check.py` and `golden-*.txt` are the upstream stock reference, not the fork's CI baseline. Use the commands in `.github/workflows/bilingual-build.yml` for this fork's complete S21/dual-language regression. The scripts and their steps are described in
[doc/BUILDING.md](../../doc/BUILDING.md#the-emulator).
