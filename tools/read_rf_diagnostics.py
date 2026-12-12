#!/usr/bin/env python3
"""Read the Candidate 3 RF snapshot via the vendor diagnostic register."""
import argparse
import json
import struct
def read_snapshot(port):
    import serial
    with serial.Serial(port, 115200, timeout=3) as conn:
        conn.reset_input_buffer()
        conn.write(bytes((0x20, 0xed, 0)))
        raw = conn.read(172)
    return parse_snapshot(raw)

def parse_snapshot(raw):
    if len(raw) != 172:
        raise RuntimeError(f"Expected 172 bytes, received {len(raw)}; check firmware and COM port")
    magic, valid, retries, *clips = struct.unpack_from("<7I", raw)
    if magic != 0x32444752:
        raise RuntimeError("Unexpected diagnostic version")
    gain = struct.unpack_from("<8f", raw, 28)
    freq, index, tags = struct.unpack_from("<3I", raw, 60)
    adc = struct.unpack_from("<6f", raw, 72)
    norm = struct.unpack_from("<4f", raw, 96)
    status, = struct.unpack_from("<I", raw, 112)
    cal = struct.unpack_from("<14f", raw, 116)
    return {
        "max_valid_gain": valid, "agc_retries": retries, "clip_counts": clips,
        "complex_gain_correction": list(zip(gain[::2], gain[1::2])),
        "frequency_hz": freq, "index": index, "sampled_gains_ref_refl_thru_ecal": [(tags >> (4*i)) & 15 for i in range(4)],
        "clip_mask": tags >> 16, "raw_adc_refl_ref_thru": list(zip(adc[::2], adc[1::2])),
        "normalized_s11_s21_before_ecal": list(zip(norm[::2], norm[1::2])),
        "calibration_status": hex(status), "standards_load_open_short_thru_leak_open_leak_short_thru_refl": list(zip(cal[::2], cal[1::2])),
    }

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    args = parser.parse_args()
    print(json.dumps(read_snapshot(args.port), indent=2))
