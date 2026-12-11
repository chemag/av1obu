#!/usr/bin/env python3

# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

"""Small IVF and OBU helpers used to build and inspect the test media.

Subcommands:

  set-rate <infile> <outfile> <rate> <scale>
      Rewrite the IVF header frame rate. Some tools (the libaom lightfield
      examples) write a 0/0 rate, which ffmpeg refuses to open.

  add-metadata <infile> <outfile>
      Insert spec-built metadata OBUs (Section 5.8 of the AV1 spec) in the
      first temporal units: metadata_scalability() in the first one, and
      metadata_timecode() in the next two. No encoder writes these, so they
      are built here, bit by bit.

  extract-bits <infile> <frame> <obu> <start_bit> [<end_bit>]
      Print the bits [start_bit, end_bit) of an OBU (bit positions counted
      from the OBU start, as in "ffmpeg -bsf:v trace_headers"), re-packed
      from bit 0 and padded with zeros, as a C byte array (8 bytes per
      line). This is how the unit test buffers that start in the middle of
      a frame header were taken from real streams.
"""

import struct
import sys


def read_ivf(data):
    header = data[:32]
    frames = []
    offset = 32
    while offset + 12 <= len(data):
        size, pts = struct.unpack("<IQ", data[offset:offset + 12])
        frames.append((pts, data[offset + 12:offset + 12 + size]))
        offset += 12 + size
    return header, frames


def write_ivf(header, frames):
    out = bytearray(header)
    struct.pack_into("<I", out, 24, len(frames))
    for pts, frame in frames:
        out += struct.pack("<IQ", len(frame), pts) + frame
    return bytes(out)


def read_leb128(data, offset):
    value = 0
    for i in range(8):
        byte = data[offset + i]
        value |= (byte & 0x7F) << (i * 7)
        if not byte & 0x80:
            return value, i + 1
    raise ValueError("invalid leb128")


def leb128(value):
    out = bytearray()
    while True:
        byte = value & 0x7F
        value >>= 7
        if value:
            out.append(byte | 0x80)
        else:
            out.append(byte)
            return bytes(out)


def split_obus(tu):
    """Return the list of (offset, length, obu_type) of a temporal unit."""
    obus = []
    offset = 0
    while offset < len(tu):
        header = tu[offset]
        obu_type = (header >> 3) & 0xF
        extension_flag = (header >> 2) & 1
        has_size_field = (header >> 1) & 1
        header_len = 1 + extension_flag
        if has_size_field:
            size, size_len = read_leb128(tu, offset + header_len)
        else:
            size, size_len = len(tu) - offset - header_len, 0
        length = header_len + size_len + size
        obus.append((offset, length, obu_type))
        offset += length
    return obus


class BitWriter:
    def __init__(self):
        self.bits = []

    def f(self, n, value):
        for i in range(n - 1, -1, -1):
            self.bits.append((value >> i) & 1)

    def trailing_bits(self):
        # Section 5.3.4: trailing_one_bit, then zero bits up to alignment
        self.bits.append(1)
        while len(self.bits) % 8:
            self.bits.append(0)

    def to_bytes(self):
        out = bytearray()
        for i in range(0, len(self.bits), 8):
            byte = 0
            for bit in self.bits[i:i + 8]:
                byte = (byte << 1) | bit
            out.append(byte)
        return bytes(out)


def metadata_obu(payload):
    # obu_header(): obu_type = OBU_METADATA (5), obu_has_size_field = 1
    return bytes([(5 << 3) | (1 << 1)]) + leb128(len(payload)) + payload


def metadata_scalability():
    # metadata_type = METADATA_TYPE_SCALABILITY (3)
    bw = BitWriter()
    bw.f(8, 3)
    # metadata_scalability() (Section 5.8.5)
    bw.f(8, 14)  # scalability_mode_idc = SCALABILITY_SS
    # scalability_structure() (Section 5.8.6)
    bw.f(2, 1)  # spatial_layers_cnt_minus_1
    bw.f(1, 1)  # spatial_layer_dimensions_present_flag
    bw.f(1, 1)  # spatial_layer_description_present_flag
    bw.f(1, 1)  # temporal_group_description_present_flag
    bw.f(3, 0)  # scalability_structure_reserved_3bits
    for width, height in ((88, 72), (176, 144)):
        bw.f(16, width)  # spatial_layer_max_width[i]
        bw.f(16, height)  # spatial_layer_max_height[i]
    for ref_id in (255, 0):
        bw.f(8, ref_id)  # spatial_layer_ref_id[i]
    groups = ((0, 1, 0, (1,)), (1, 1, 1, (1, 2)))
    bw.f(8, len(groups))  # temporal_group_size
    for temporal_id, tswitch, sswitch, ref_pic_diffs in groups:
        bw.f(3, temporal_id)  # temporal_group_temporal_id[i]
        bw.f(1, tswitch)  # temporal_group_temporal_switching_up_point_flag
        bw.f(1, sswitch)  # temporal_group_spatial_switching_up_point_flag
        bw.f(3, len(ref_pic_diffs))  # temporal_group_ref_cnt[i]
        for diff in ref_pic_diffs:
            bw.f(8, diff)  # temporal_group_ref_pic_diff[i][j]
    bw.trailing_bits()
    return bw.to_bytes()


def metadata_timecode(full):
    # metadata_type = METADATA_TYPE_TIMECODE (5)
    bw = BitWriter()
    bw.f(8, 5)
    # metadata_timecode() (Section 5.8.7)
    bw.f(5, 0 if full else 4)  # counting_type
    bw.f(1, 1 if full else 0)  # full_timestamp_flag
    bw.f(1, 0 if full else 1)  # discontinuity_flag
    bw.f(1, 0 if full else 1)  # cnt_dropped_flag
    bw.f(9, 7 if full else 300)  # n_frames
    if full:
        bw.f(6, 30)  # seconds_value
        bw.f(6, 5)  # minutes_value
        bw.f(5, 1)  # hours_value
        bw.f(5, 0)  # time_offset_length
    else:
        bw.f(1, 1)  # seconds_flag
        bw.f(6, 59)  # seconds_value
        bw.f(1, 1)  # minutes_flag
        bw.f(6, 0)  # minutes_value
        bw.f(1, 0)  # hours_flag
        bw.f(5, 10)  # time_offset_length
        bw.f(10, 513)  # time_offset_value
    bw.trailing_bits()
    return bw.to_bytes()


def do_set_rate(argv):
    infile, outfile, rate, scale = argv
    data = bytearray(open(infile, "rb").read())
    struct.pack_into("<II", data, 16, int(rate), int(scale))
    open(outfile, "wb").write(data)


def do_add_metadata(argv):
    infile, outfile = argv
    header, frames = read_ivf(open(infile, "rb").read())
    payloads = (metadata_scalability(), metadata_timecode(True),
                metadata_timecode(False))
    out_frames = []
    for num, (pts, tu) in enumerate(frames):
        if num < len(payloads):
            # insert after the temporal delimiter and the sequence header
            # (if any), and before the first frame (header) OBU
            obus = split_obus(tu)
            pos = 0
            for offset, length, obu_type in obus:
                if obu_type not in (1, 2):
                    break
                pos = offset + length
            tu = tu[:pos] + metadata_obu(payloads[num]) + tu[pos:]
        out_frames.append((pts, tu))
    open(outfile, "wb").write(write_ivf(header, out_frames))


def do_extract_bits(argv):
    infile, frame_num, obu_num, start_bit = argv[:4]
    _, frames = read_ivf(open(infile, "rb").read())
    tu = frames[int(frame_num)][1]
    offset, length, _ = split_obus(tu)[int(obu_num)]
    obu = tu[offset:offset + length]
    end_bit = int(argv[4]) if len(argv) > 4 else 8 * len(obu)
    bits = []
    for pos in range(int(start_bit), end_bit):
        bits.append((obu[pos // 8] >> (7 - (pos % 8))) & 1)
    bw = BitWriter()
    bw.bits = bits + [0] * ((8 - len(bits) % 8) % 8)
    out = bw.to_bytes()
    print("// %i bits" % len(bits))
    for i in range(0, len(out), 8):
        line = ", ".join("0x%02x" % b for b in out[i:i + 8])
        print(line + ("," if i + 8 < len(out) else ""))


def main(argv):
    commands = {
        "set-rate": (do_set_rate, 4),
        "add-metadata": (do_add_metadata, 2),
        "extract-bits": (do_extract_bits, 4),
    }
    if len(argv) < 2 or argv[1] not in commands:
        print(__doc__)
        return 1
    func, nargs = commands[argv[1]]
    if len(argv) - 2 < nargs:
        print(__doc__)
        return 1
    func(argv[2:])
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
