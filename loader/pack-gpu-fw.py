#!/usr/bin/env python3
"""Pack locally supplied PS4 GPU firmware into the PS4GPUFW v1 store.

No downloads, embedded firmware, or repository payloads are used.
"""
import argparse
import pathlib
import struct
import sys
import tempfile

MAGIC = 0x5746555047345350
VERSION = 1
MAX_TOTAL = 256 * 1024
SUFFIXES = ("pfp", "me", "ce", "mec", "mec2", "rlc", "sdma", "sdma1")
HEADER_SIZE = 80
HEADER_BYTES = {"pfp": 44, "me": 44, "ce": 44, "mec": 44, "mec2": 44, "rlc": 52, "sdma": 48, "sdma1": 48}


def validate(data):
    if len(data) < HEADER_SIZE or len(data) > MAX_TOTAL:
        raise ValueError("invalid store length")
    magic, version, total = struct.unpack_from("<QII", data)
    if (magic, version, total) != (MAGIC, VERSION, len(data)):
        raise ValueError("invalid PS4GPUFW header")
    ranges = []
    for i in range(8):
        off, size = struct.unpack_from("<II", data, 16 + i * 8)
        if size < 64 or size > 65536 or off < HEADER_SIZE or off > total or size > total - off or off & 3:
            raise ValueError(f"invalid firmware entry {i}")
        if any(off < hi and lo < off + size for lo, hi in ranges):
            raise ValueError(f"overlapping firmware entry {i}")
        ranges.append((off, off + size))


def pack(directory):
    blobs = []
    for suffix in SUFFIXES:
        candidates = sorted(directory.glob(f"*_{suffix}.bin"))
        if len(candidates) != 1:
            raise ValueError(f"expected exactly one *_{suffix}.bin; found {len(candidates)}")
        data = candidates[0].read_bytes()
        header = HEADER_BYTES[suffix]
        if len(data) < header or len(data) > 65536 or len(data) & 3:
            raise ValueError(f"{candidates[0].name}: invalid image size for firmware kind")
        size_bytes, header_bytes, version = struct.unpack_from("<III", data, 0)
        ucode_size, ucode_offset = struct.unpack_from("<II", data, 20)
        if size_bytes != len(data) or header_bytes != header or version != 1:
            raise ValueError(f"{candidates[0].name}: wrong size/header/version (expected v1.0 header {header})")
        if not ucode_size or ucode_size & 3 or ucode_offset & 3 or ucode_offset < header:
            raise ValueError(f"{candidates[0].name}: invalid microcode size/alignment")
        if ucode_offset > len(data) or ucode_size > len(data) - ucode_offset:
            raise ValueError(f"{candidates[0].name}: invalid microcode range")
        if suffix in ("pfp", "me", "ce", "mec", "mec2"):
            jt_offset, jt_size = struct.unpack_from("<II", data, 36)
        elif suffix in ("sdma", "sdma1"):
            jt_offset, jt_size = struct.unpack_from("<II", data, 40)
        else:
            jt_offset, jt_size = 0, 0
        words = ucode_size // 4
        if jt_size and (jt_offset > words or jt_size > words - jt_offset):
            raise ValueError(f"{candidates[0].name}: jump table exceeds microcode")
        blobs.append(data)

    out = bytearray(HEADER_SIZE)
    entries = []
    for data in blobs:
        while len(out) & 3:
            out.append(0)
        offset = len(out)
        if offset + len(data) > MAX_TOTAL:
            raise ValueError("packed firmware exceeds 256 KiB")
        entries.append((offset, len(data)))
        out.extend(data)
    struct.pack_into("<QII", out, 0, MAGIC, VERSION, len(out))
    for i, (offset, size) in enumerate(entries):
        struct.pack_into("<II", out, 16 + i * 8, offset, size)
    validate(out)
    return bytes(out)


def self_test():
    with tempfile.TemporaryDirectory() as td:
        root = pathlib.Path(td)
        for suffix in SUFFIXES:
            blob = bytearray(128)
            struct.pack_into("<III", blob, 0, 128, HEADER_BYTES[suffix], 1)
            struct.pack_into("<II", blob, 20, 64, 64)
            (root / f"liverpool_{suffix}.bin").write_bytes(blob)
        data = pack(root)
        validate(data)
        bad = bytearray(data)
        bad[0] ^= 1
        try:
            validate(bad)
        except ValueError:
            return data
        raise AssertionError("corrupt header passed validation")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--directory", type=pathlib.Path)
    parser.add_argument("--output", type=pathlib.Path)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    try:
        if args.self_test:
            data = self_test()
            if args.output is not None:
                args.output.write_bytes(data)
            print("PS4GPUFW packer self-test: PASS")
            return 0
        if args.directory is None or args.output is None:
            parser.error("--directory and --output are required")
        data = pack(args.directory)
        args.output.write_bytes(data)
        print(f"validated PS4GPUFW store: {len(data)} bytes")
        return 0
    except (OSError, ValueError, AssertionError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
