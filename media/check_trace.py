#!/usr/bin/env python3

# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

"""Cross-check the av1obu dump against "ffmpeg -bsf:v trace_headers".

For each stream, the script runs the av1obu tool (one field per line), and
compares, OBU by OBU, every coded syntax element in the ffmpeg trace (the
.ivf.bsf files) with the value that av1obu dumps:

* a trace field that av1obu does not dump is an error (MISSING),
* a field with a different value is an error (MISMATCH),
* a field that av1obu dumps, and is not in the trace, is an error (EXTRA),
  unless it is a derived value (any name with an uppercase letter, e.g.
  FrameWidth or TileCols), or a known inferred or folded element (see
  OURS_ONLY below).

The av1obu dump only prints the coded syntax elements (plus derived
values), so the comparison goes both ways.

Usage:
  check_trace.py [--av1obu <tool>] <stream.ivf>...
(each stream needs its <stream.ivf>.bsf trace next to it)
"""

import argparse
import re
import subprocess
import sys

TRACE_FIELD_RE = re.compile(
    r"^\[trace_headers @ [^\]]+\] (\d+)\s+(\S+)\s+([01]*)\s*=\s*(-?\d+)\s*$")
TRACE_SECTION_RE = re.compile(r"^\[trace_headers @ [^\]]+\] ([A-Za-z].*)$")

# trace fields that are not syntax elements of a parsed header
TRACE_IGNORE_RE = re.compile(
    r"^(trailing_one_bit|trailing_zero_bit|zero_bit|frame_header_copy\[.*|"
    r"itu_t_t35_payload_bytes\[.*|obu_padding_byte\[.*|payload\[.*|"
    # ffmpeg's subexp() decoding steps (the decoded value is checked)
    r"subexp_more_bits|subexp_bits|subexp_final_bits)$")

# ffmpeg names that differ from av1obu (spec) names
TRACE_RENAME = {
    "delta_frame_id_minus1": "delta_frame_id_minus_1",
    "tile_size_bytes_minus1": "tile_size_bytes_minus_1",
    "golden_frame_idx": "gold_frame_idx",
    # increment_tile_{cols,rows}_log2 are folded into the final values
    "tile_cols_log2": "TileColsLog2",
    "tile_rows_log2": "TileRowsLog2",
    # ffmpeg folds tx_mode_select into TxMode
    "tx_mode": "TxMode",
}
TRACE_RENAME_RE = [
    # read_delta_q()
    (re.compile(r"^delta_q_(\w+?)\.delta_coded$"), r"delta_coded_\1"),
    (re.compile(r"^delta_q_(\w+?)\.delta_q$"), r"delta_q_\1"),
    # ffmpeg prints the decode_subexp() value of each global motion param
    (re.compile(r"^gm_params(\[\d+\]\[\d+\])$"), r"subexp_value\1"),
]

# av1obu fields that are not in the trace
OURS_ONLY = {
    # metadata, not syntax
    "frame_num", "pts", "size", "offset", "length", "parsed_length",
    # folded by ffmpeg into another field (TxMode, lr_unit_shift)
    "tx_mode_select", "lr_unit_extra_shift",
    # the derived global motion params (ffmpeg does not reconstruct them)
    "gm_params",
    # tile data, and tile list entries (ffmpeg does not parse them)
    "tile_size_minus_1", "anchor_frame_idx", "anchor_tile_row",
    "anchor_tile_col", "tile_data_size_minus_1",
    # a redundant frame header (ffmpeg prints its bits as
    # frame_header_copy[])
    "frame_header_copy",
    # inferred values that the (older) sequence header dump prints
    "seq_force_screen_content_tools", "seq_force_integer_mv", "seq_tier",
    "decoder_model_present_for_this_op",
    "initial_display_delay_present_for_this_op",
    # inferred values that the (older) color config dump prints
    "subsampling_x", "subsampling_y", "color_range",
    # the parsed part of an av1C box
    "marker", "version",
}


def parse_trace(path):
    """Return the list of OBUs, each a dict with "fields" (name -> value)
    and "partial" (ffmpeg failed to read it)."""
    obus = []
    current = None
    in_packets = False
    for line in open(path, errors="replace"):
        line = line.rstrip("\n")
        # ffmpeg first traces the extradata (the sequence header of the
        # container), which is not an OBU of the stream
        if "] Packet: " in line:
            in_packets = True
            current = None
            continue
        if not in_packets:
            continue
        if "Failed to read unit" in line or "Bitstream ended" in line:
            if current is not None:
                current["partial"] = True
            continue
        m = TRACE_SECTION_RE.match(line)
        if m and not TRACE_FIELD_RE.match(line):
            section = m.group(1).strip()
            if section == "OBU header":
                current = {"fields": {}, "partial": False, "sections": []}
                obus.append(current)
            elif current is not None and not section.startswith("Packet"):
                current["sections"].append(section)
            continue
        m = TRACE_FIELD_RE.match(line)
        if m is None or current is None:
            continue
        name, value = m.group(2), int(m.group(4))
        if TRACE_IGNORE_RE.match(name):
            continue
        base, sep, index = name.partition("[")
        name = TRACE_RENAME.get(base, base) + sep + index
        for regexp, repl in TRACE_RENAME_RE:
            name = regexp.sub(repl, name)
        current["fields"][name] = value
    return obus


LEAF_RE = re.compile(r"^\s*([A-Za-z_][\w\[\]]*): (-?\d+)")
ARRAY_RE = re.compile(r"^\s*([A-Za-z_][\w\[\]]*) \{((?: -?\d+)*) \}$")


def parse_dump(text):
    """Return the list of OBUs of an av1obu --no-as-one-line dump, each a
    dict name -> value (arrays expanded as name[i])."""
    obus = []
    current = None
    depth = 0
    for line in text.splitlines():
        if line.startswith("obu {"):
            current = {}
            obus.append(current)
            depth = 1
            continue
        if current is None:
            continue
        if depth == 0:
            # outside an OBU (e.g. "frame { ... }" IVF lines)
            continue
        m = ARRAY_RE.match(line)
        if m:
            values = m.group(2).split()
            for i, v in enumerate(values):
                current["%s[%i]" % (m.group(1), i)] = int(v)
            continue
        m = LEAF_RE.match(line)
        if m:
            current[m.group(1)] = int(m.group(2))
            continue
        if line.rstrip().endswith("{"):
            depth += 1
        elif line.strip() == "}":
            depth -= 1
    return obus


def is_ours_only(name):
    base = name.split("[")[0]
    return any(c.isupper() for c in base) or base in OURS_ONLY


def check_stream(av1obu, path, verbose):
    trace = parse_trace(path + ".bsf")
    proc = subprocess.run([av1obu, "--no-as-one-line", path],
                          capture_output=True, text=True)
    ours = parse_dump(proc.stdout)
    errors = []
    if len(trace) != len(ours):
        errors.append("OBU count: trace %i, av1obu %i" % (len(trace),
                                                         len(ours)))
    checked = 0
    names = set()
    for num, (tobu, oobu) in enumerate(zip(trace, ours)):
        for name, value in tobu["fields"].items():
            names.add(name.split("[")[0])
            if name not in oobu:
                errors.append("obu %i: MISSING %s (trace %i)" %
                              (num, name, value))
            elif oobu[name] != value:
                errors.append("obu %i: MISMATCH %s (trace %i, av1obu %i)" %
                              (num, name, value, oobu[name]))
            else:
                checked += 1
        if tobu["partial"]:
            # ffmpeg stopped mid-OBU: only check what it read
            continue
        for name, value in oobu.items():
            if name not in tobu["fields"] and not is_ours_only(name):
                errors.append("obu %i: EXTRA %s (av1obu %i)" %
                              (num, name, value))
    status = "ok" if not errors else "FAILED"
    print("%s: %s (%i OBUs, %i fields checked, %i distinct names, exit %i)" %
          (path, status, len(ours), checked, len(names), proc.returncode))
    for error in errors[:(None if verbose else 20)]:
        print("  " + error)
    if proc.returncode != 0:
        errors.append("av1obu exit code %i" % proc.returncode)
    return not errors, names


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument("--av1obu", default="../build/tools/av1obu",
                        help="av1obu tool binary")
    parser.add_argument("-v", "--verbose", action="store_true")
    parser.add_argument("--list-names", action="store_true",
                        help="print the names of the checked fields")
    parser.add_argument("streams", nargs="+")
    options = parser.parse_args(argv[1:])
    all_ok = True
    all_names = set()
    for path in options.streams:
        ok, names = check_stream(options.av1obu, path, options.verbose)
        all_ok = all_ok and ok
        all_names |= names
    print("%i streams, %i distinct field names checked: %s" %
          (len(options.streams), len(all_names),
           "ok" if all_ok else "FAILED"))
    if options.list_names:
        print(" ".join(sorted(all_names)))
    return 0 if all_ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
