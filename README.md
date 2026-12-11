# av1obu: A Library and Tool to Parse AV1 OBUs

# Summary

av1obu is an AV1 OBU (Open Bitstream Unit) parser. It is a C++ library plus
a CLI tool that accepts an AV1 stream and dumps the contents of the parsed
OBUs. It follows the design of [h264nal](https://github.com/chemag/h264nal)
and [h265nal](https://github.com/chemag/h265nal): one parser class per
syntax structure, immutable parsed states, optional `fdump()` text output,
unit tests built from real encodes, and fuzzers auto-generated from the unit
tests.

The goal is to give [liblcvm](https://github.com/chemag/liblcvm) (and
anybody else) the AV1 codec-level information that lives in the bitstream,
and not in the container: colorimetry, bit depth, chroma format, profile and
level, timing info, and per-frame type information.


# 1. Supported Syntax

The parser is based on the AV1 Bitstream & Decoding Process Specification
(version 1.0.0 with Errata 1), and on the AV1 Codec ISO Media File Format
Binding spec (for `av1C`).

| Syntax structure                    | Spec section | Status            |
|-------------------------------------|--------------|-------------------|
| `obu_header()`, extension header    | 5.3.2, 5.3.3 | full              |
| `open_bitstream_unit()`             | 5.3.1        | full              |
| `sequence_header_obu()`             | 5.5.1        | full              |
| `color_config()`                    | 5.5.2        | full              |
| `timing_info()`                     | 5.5.3        | full              |
| `decoder_model_info()`              | 5.5.4        | full              |
| `operating_parameters_info()`       | 5.5.5        | full              |
| `metadata_obu()`: HDR CLL, HDR MDCV | 5.8.2, 5.8.3 | full              |
| `metadata_obu()`: ITU-T T.35        | 5.8.4        | country code only |
| `uncompressed_header()`             | 5.9.2        | partial           |
| `temporal_point_info()`             | 5.9.31       | full              |
| `AV1CodecConfigurationRecord`       | ISOBMFF 2.3  | full              |

The frame header is currently parsed up to `primary_ref_frame`: that covers
the frame type, the show/showable flags, the presentation time, the frame
id, and the order hint. Tile data is not parsed (in the same way that
h264nal and h265nal do not parse slice data).

Input formats:

* IVF files (detected by their "DKIF" signature). Each IVF frame is one
  temporal unit.
* Low-overhead bitstream format (Section 5.2 of the AV1 spec): a sequence
  of OBUs, each with its own size field. This is the format of an MP4
  sample, of the `av1C` configOBUs, and of `ffmpeg -f obu` output.
* `av1C` box payloads (without the box header), via `--av1c-file`.


# 2. Build Instructions

Get the git repo, and then build using cmake.

```
$ git clone https://github.com/chemag/av1obu
$ cd av1obu
$ mkdir build
$ cd build
$ cmake ..
$ make
```

Some cmake options:

* `-DCMAKE_BUILD_TYPE=Debug`: strict warnings, with `-Werror`.
* `-DBUILD_AV1_TESTS=OFF`: do not build the unit tests.
* `-DBUILD_CLANG_FUZZER=ON`: build the fuzzers (requires clang).

`make check-debug` (in the top directory) builds in Debug mode with both gcc
and clang, and runs the unit tests.

The unit tests need gtest and gmock (`gtest-devel` and `gmock-devel` in
Fedora, `libgtest-dev` and `libgmock-dev` in Debian/Ubuntu).


# 3. Usage

```
$ ./tools/av1obu ../media/av1.420.10bit.ivf --no-as-one-line
ivf_header {
  signature: DKIF
  ...
}
frame { frame_num: 0 pts: 0 size: 1002 }
obu {
  obu_header {
    obu_forbidden_bit: 0
    obu_type: 2
    ...
```

Some options:

* `--no-as-one-line`: one field per line (the default is one OBU per line).
* `--add-offset`, `--add-length`, `--add-parsed-length`: add OBU offsets
  (file offsets) and lengths.
* `--dump-length`: dump one CSV line per OBU, including the frame type and
  the show flags of frame OBUs.
* `--av1c-file <file>`: parse an `av1C` payload first. Its sequence header
  is used to parse the frame headers of a stream that has none.
* `--ivf`, `--obu`: force the input format.

The exit code is 0 if every OBU was parsed, 1 if any OBU (or trailing data)
could not be parsed, and 2 if the stream uses syntax that the parser does
not support yet.


# 4. Library Usage

There are 3 integration levels, like in h264nal:

* `Av1BitstreamParser::ParseBitstream()` and
  `Av1BitstreamParser::ParseIvfBitstream()`: parse a full low-overhead
  bitstream or IVF file.
* `Av1ObuParser::ParseObu()`: parse a single OBU.
* `Av1ConfigurationBoxParser::ParseConfigurationBox()`: parse an `av1C`
  payload.

An `Av1BitstreamParserState` keeps the active sequence header across calls,
so that frame headers can be parsed.

```
av1obu::Av1BitstreamParserState state;
av1obu::ParsingOptions parsing_options;
auto av1c = av1obu::Av1ConfigurationBoxParser::ParseConfigurationBox(
    data, length, &state, parsing_options);
if (av1c != nullptr && state.sequence_header != nullptr) {
  const auto& cc = state.sequence_header->color_config;
  // cc->color_primaries, cc->transfer_characteristics, ...
}
```


# 5. Testing and Fuzzing

Every parser has a unit test (`test/`), using byte buffers taken from real
encodes (libaom, aomenc, and SVT-AV1) in `media/`, and cross-checked against
`ffmpeg -bsf:v trace_headers` (the `.bsf` files in `media/`).

The fuzzers (`fuzz/`) are auto-generated from the unit tests with
`fuzz/converter.py` (run `make` in `fuzz/`): the code between the
`fuzzer::conv: begin` and `fuzzer::conv: end` markers becomes the fuzzer,
and the `fuzzer::conv: data` buffers become the seed corpus (`fuzz/corpus/`).
See the h264nal `fuzz/README.md` for details.


# 6. License

av1obu is BSD licensed, as found in the [LICENSE](LICENSE) file. The bit
buffer (`rtc_common`) comes from WebRTC, under its own BSD license.
