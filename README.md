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

Similar projects include [h264nal](https://github.com/chemag/h264nal),
[h265nal](https://github.com/chemag/h265nal),
[h266nal](https://github.com/chemag/h266nal),
[vp9hdr](https://github.com/chemag/vp9hdr), and
[av2obu](https://github.com/chemag/av2obu).


# 1. Supported Syntax

The parser is based on the AV1 Bitstream & Decoding Process Specification
(version 1.0.0 with Errata 1), and on the AV1 Codec ISO Media File Format
Binding spec (for `av1C`).

| Syntax structure                             | Spec section     | Status                |
|----------------------------------------------|------------------|-----------------------|
| `obu_header()`, extension header             | 5.3.2, 5.3.3     | full                  |
| `open_bitstream_unit()`                      | 5.3.1            | full                  |
| `sequence_header_obu()`                      | 5.5.1            | full                  |
| `color_config()`                             | 5.5.2            | full                  |
| `timing_info()`                              | 5.5.3            | full                  |
| `decoder_model_info()`                       | 5.5.4            | full                  |
| `operating_parameters_info()`                | 5.5.5            | full                  |
| `temporal_delimiter_obu()`                   | 5.6              | full                  |
| `padding_obu()`                              | 5.7              | skipped               |
| `metadata_obu()`: ITU-T T.35                 | 5.8.2            | country code only     |
| `metadata_obu()`: HDR CLL, HDR MDCV          | 5.8.3, 5.8.4     | full                  |
| `metadata_obu()`: scalability                | 5.8.5, 5.8.6     | full                  |
| `metadata_obu()`: timecode                   | 5.8.7            | full                  |
| `frame_header_obu()`, `frame_header_copy()`  | 5.9.1            | full                  |
| `uncompressed_header()`                      | 5.9.2            | full                  |
| `frame_size()`, `superres_params()`          | 5.9.5 to 5.9.9   | full                  |
| `read_interpolation_filter()`                | 5.9.10           | full                  |
| `loop_filter_params()`                       | 5.9.11           | full                  |
| `quantization_params()`, `read_delta_q()`    | 5.9.12, 5.9.13   | full                  |
| `segmentation_params()`                      | 5.9.14           | full                  |
| `tile_info()`                                | 5.9.15, 5.9.16   | full                  |
| `delta_q_params()`, `delta_lf_params()`      | 5.9.17, 5.9.18   | full                  |
| `cdef_params()`                              | 5.9.19           | full                  |
| `lr_params()`                                | 5.9.20           | full                  |
| `read_tx_mode()` to `frame_reference_mode()` | 5.9.21 to 5.9.23 | full                  |
| `global_motion_params()`                     | 5.9.24 to 5.9.29 | full                  |
| `film_grain_params()`                        | 5.9.30           | full                  |
| `temporal_point_info()`                      | 5.9.31           | full                  |
| `frame_obu()`                                | 5.10             | full                  |
| `tile_group_obu()`                           | 5.11.1           | header and tile sizes |
| `tile_list_obu()`, `tile_list_entry()`       | 5.12.1, 5.12.2   | entry headers         |
| `AV1CodecConfigurationRecord`                | ISOBMFF 2.3      | full                  |

The frame header parsing keeps the reference frame state that the frame
headers depend on, in `Av1BitstreamParserState`: the reference frame
update and loading processes (Sections 7.20 and 7.21), `set_frame_refs()`
(Section 7.8), `load_previous()`, `load_grain_params()`, and
`show_existing_frame` (including the key frame refresh). Parsing an inter
frame header on its own (with a fresh state) works only when the header
does not depend on its references.

Not parsed: the tile data (`decode_tile()`), the coded tile data of the
tile list entries, the ITU-T T.35 payload, and the payload of unregistered
metadata types. This is the same split as in h264nal and h265nal, which do
not parse slice data.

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
* `--dump-length`: dump one CSV line per OBU, including the frame type, the
  show flags, the frame size (the upscaled width and the height), and
  `refresh_frame_flags` of frame header OBUs.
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

An `Av1BitstreamParserState` keeps the active sequence header and the
reference frame state across calls, so that frame headers (and tile groups)
can be parsed.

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

`media/check_trace.py` checks the whole dump of every stream in `media/`
against its trace, field by field: run `make check` in `media/` (set
`AV1OBU` to the tool binary). Some syntax is in no stream that an encoder
writes (scalability and timecode metadata): `media/ivf_utils.py` adds it to
a stream, built from the spec syntax.

The fuzzers (`fuzz/`) are auto-generated from the unit tests with
`fuzz/converter.py` (run `make` in `fuzz/`): the code between the
`fuzzer::conv: begin` and `fuzzer::conv: end` markers becomes the fuzzer,
and the `fuzzer::conv: data` buffers become the seed corpus (`fuzz/corpus/`).
See the h264nal `fuzz/README.md` for details.
The corpus (the seeds plus the coverage the fuzzing campaigns found) lives
in the [av1obu-fuzzcorpus](https://github.com/chemag/av1obu-fuzzcorpus) repo,
as the `fuzz/corpus` submodule, not checked out by default: get it with
`git submodule update --init --checkout --depth 1 -- fuzz/corpus`.

The fuzz build (`-DBUILD_CLANG_FUZZER=ON`) enables UBSan's
unsigned-integer-overflow and implicit-conversion checks, which are
recoverable: a report is printed, and the run goes on. libstdc++ has some
unsigned arithmetic that wraps on purpose, and the checks flag it inside
its own headers, e.g. `std::__do_uninit_fill_n()` (`stl_uninitialized.h`),
which every `std::vector(n, value)` and `assign(n, value)` reaches. These
are not av1obu bugs. `fuzz/ubsan.supp` suppresses them (one entry per
libstdc++ header, with the reason). Run the fuzzers, and the instrumented
unit tests, with it (the path is relative to the current directory):

```
$ UBSAN_OPTIONS=suppressions=fuzz/ubsan.supp build/fuzz/<name>_fuzzer ...
```

UBSan applies suppressions to recoverable checks only. Add a header to the
file only after checking that the report is inside the library's own code,
not a wrap in av1obu passed in.


# 6. License

av1obu is BSD licensed, as found in the [LICENSE](LICENSE) file. The bit
buffer (`rtc_common`) comes from WebRTC, under its own BSD license.
