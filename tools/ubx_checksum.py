#!/usr/bin/env python3
"""Build u-blox UBX-CFG-VALSET messages (protocol 27+, e.g. M10) and print them as a C array.

Usage:
    tools/ubx_checksum.py                        # prints the messages used by Stratoscout
    tools/ubx_checksum.py 0x20110021 6 --size 1  # any key/value (size in bytes: 1, 2, 4 or 8)
"""
import argparse
import struct

LAYER_RAM, LAYER_BBR, LAYER_FLASH = 0x01, 0x02, 0x04


def ubx(msg_class: int, msg_id: int, payload: bytes) -> bytes:
    body = bytes([msg_class, msg_id]) + struct.pack("<H", len(payload)) + payload
    ck_a = ck_b = 0
    for byte in body:
        ck_a = (ck_a + byte) & 0xFF
        ck_b = (ck_b + ck_a) & 0xFF
    return b"\xB5\x62" + body + bytes([ck_a, ck_b])


def valset(key: int, value: int, size: int, layers: int = LAYER_RAM) -> bytes:
    fmt = {1: "<B", 2: "<H", 4: "<I", 8: "<Q"}[size]
    payload = bytes([0x00, layers, 0x00, 0x00]) + struct.pack("<I", key) + struct.pack(fmt, value)
    return ubx(0x06, 0x8A, payload)


def as_c_array(name: str, msg: bytes) -> str:
    items = ",".join(f"0x{b:02X}" for b in msg)
    return f"const uint8_t {name}[] = {{{items}}};"


DEFAULTS = [
    ("ubxNmeaOn", 0x10740002, 1, 1),    # CFG-UART1OUTPROT-NMEA = 1
    ("ubxAirborne", 0x20110021, 6, 1),  # CFG-NAVSPG-DYNMODEL = 6 (airborne <1g)
]

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("key", nargs="?", type=lambda s: int(s, 0))
    parser.add_argument("value", nargs="?", type=lambda s: int(s, 0))
    parser.add_argument("--size", type=int, default=1, choices=[1, 2, 4, 8])
    parser.add_argument("--layers", type=lambda s: int(s, 0), default=LAYER_RAM)
    args = parser.parse_args()

    if args.key is None:
        for name, key, value, size in DEFAULTS:
            print(as_c_array(name, valset(key, value, size)))
    else:
        print(as_c_array("ubxMsg", valset(args.key, args.value, args.size, args.layers)))
