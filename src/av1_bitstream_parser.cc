/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_bitstream_parser.h"

#include <stdio.h>

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_ivf_parser.h"
#include "av1_obu_parser.h"

namespace av1obu {

namespace {
std::unique_ptr<Av1BitstreamParser::BitstreamState> ParseBitstreamAtOffset(
    const uint8_t* data, size_t length, size_t base_offset,
    Av1BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  auto bitstream = std::make_unique<Av1BitstreamParser::BitstreamState>();

  // Section 5.2 ("Low overhead bitstream format syntax"):
  // bitstream( sz ) {
  //   while ( sz > 0 ) {
  //     temporal_unit( sz )
  //   }
  // }
  // where each OBU carries its own size (obu_has_size_field).
  size_t offset = 0;
  while (offset < length) {
    auto obu = Av1ObuParser::ParseObu(data + offset, length - offset,
                                      bitstream_parser_state, parsing_options);
    if (obu == nullptr) {
      // cannot parse the OBU: we cannot find the next one either
      bitstream->unparsed_length = length - offset;
      break;
    }
    obu->offset = base_offset + offset;
    offset += obu->length;
    bitstream->obus.push_back(std::move(obu));
  }
  return bitstream;
}
}  // namespace

std::unique_ptr<Av1BitstreamParser::BitstreamState>
Av1BitstreamParser::ParseBitstream(
    const uint8_t* data, size_t length,
    Av1BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  return ParseBitstreamAtOffset(data, length, 0, bitstream_parser_state,
                                parsing_options);
}

std::unique_ptr<Av1BitstreamParser::BitstreamState>
Av1BitstreamParser::ParseBitstream(const uint8_t* data, size_t length,
                                   ParsingOptions parsing_options) noexcept {
  Av1BitstreamParserState bitstream_parser_state;
  return ParseBitstream(data, length, &bitstream_parser_state, parsing_options);
}

std::unique_ptr<Av1BitstreamParser::IvfBitstreamState>
Av1BitstreamParser::ParseIvfBitstream(
    const uint8_t* data, size_t length,
    Av1BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  auto ivf_bitstream = std::make_unique<IvfBitstreamState>();
  ivf_bitstream->ivf = Av1IvfParser::ParseIvf(data, length);
  if (ivf_bitstream->ivf == nullptr) {
    return nullptr;
  }
  for (const auto& frame : ivf_bitstream->ivf->frames) {
    ivf_bitstream->frames.push_back(ParseBitstreamAtOffset(
        data + frame.offset, frame.frame_size, frame.offset,
        bitstream_parser_state, parsing_options));
  }
  return ivf_bitstream;
}

std::unique_ptr<Av1BitstreamParser::IvfBitstreamState>
Av1BitstreamParser::ParseIvfBitstream(const uint8_t* data, size_t length,
                                      ParsingOptions parsing_options) noexcept {
  Av1BitstreamParserState bitstream_parser_state;
  return ParseIvfBitstream(data, length, &bitstream_parser_state,
                           parsing_options);
}

#ifdef FDUMP_DEFINE
void Av1BitstreamParser::BitstreamState::fdump(
    FILE* outfp, int indent_level, ParsingOptions parsing_options) const {
  for (const auto& obu : obus) {
    obu->fdump(outfp, indent_level, parsing_options);
    fprintf(outfp, "\n");
  }
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
