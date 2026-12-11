/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_ivf_parser.h"
#include "av1_obu_parser.h"

namespace av1obu {

// A class for parsing out an AV1 bitstream.
class Av1BitstreamParser {
 public:
  // The parsed state of a low-overhead bitstream (a list of parsed OBUs).
  struct BitstreamState {
    BitstreamState() = default;
    ~BitstreamState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    BitstreamState(const BitstreamState&) = delete;
    BitstreamState(BitstreamState&&) = delete;
    BitstreamState& operator=(const BitstreamState&) = delete;
    BitstreamState& operator=(BitstreamState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // OBUs
    std::vector<std::unique_ptr<struct Av1ObuParser::ObuState>> obus;
    // bytes at the end of the buffer that could not be parsed as an OBU
    size_t unparsed_length = 0;
  };

  // The parsed state of an IVF file: the IVF headers, plus one parsed
  // low-overhead bitstream (temporal unit) per IVF frame.
  struct IvfBitstreamState {
    IvfBitstreamState() = default;
    ~IvfBitstreamState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    IvfBitstreamState(const IvfBitstreamState&) = delete;
    IvfBitstreamState(IvfBitstreamState&&) = delete;
    IvfBitstreamState& operator=(const IvfBitstreamState&) = delete;
    IvfBitstreamState& operator=(IvfBitstreamState&&) = delete;

    std::unique_ptr<struct Av1IvfParser::IvfState> ivf;
    // one entry per ivf->frames entry. OBU offsets are file offsets.
    std::vector<std::unique_ptr<BitstreamState>> frames;
  };

  // Parse a low-overhead bitstream (Section 5.2 of the AV1 spec: a
  // sequence of OBUs, each with obu_has_size_field set, except maybe the
  // last one), e.g. an MP4 sample, the av1C configOBUs, or a ".obu" file.
  static std::unique_ptr<BitstreamState> ParseBitstream(
      const uint8_t* data, size_t length,
      Av1BitstreamParserState* bitstream_parser_state,
      ParsingOptions parsing_options) noexcept;
  // Same, with an internal bitstream parser state.
  static std::unique_ptr<BitstreamState> ParseBitstream(
      const uint8_t* data, size_t length,
      ParsingOptions parsing_options) noexcept;

  // Parse an IVF file containing an AV1 stream.
  static std::unique_ptr<IvfBitstreamState> ParseIvfBitstream(
      const uint8_t* data, size_t length,
      Av1BitstreamParserState* bitstream_parser_state,
      ParsingOptions parsing_options) noexcept;
  static std::unique_ptr<IvfBitstreamState> ParseIvfBitstream(
      const uint8_t* data, size_t length,
      ParsingOptions parsing_options) noexcept;
};

}  // namespace av1obu
