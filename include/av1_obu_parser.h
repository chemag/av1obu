/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_frame_header_parser.h"
#include "av1_metadata_parser.h"
#include "av1_obu_header_parser.h"
#include "av1_sequence_header_parser.h"
#include "av1_tile_group_parser.h"
#include "av1_tile_list_parser.h"
#include "rtc_common.h"

namespace av1obu {

// A class for parsing out an OBU (`open_bitstream_unit()`, as defined in
// Section 5.3.1 of the AV1 spec).
class Av1ObuParser {
 public:
  // The parsed state of the OBU.
  struct ObuState {
    ObuState() = default;
    ~ObuState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ObuState(const ObuState&) = delete;
    ObuState(ObuState&&) = delete;
    ObuState& operator=(const ObuState&) = delete;
    ObuState& operator=(ObuState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // metadata (not part of the syntax)
    // offset of the OBU start (obu_header()) in the parsed buffer
    size_t offset = 0;
    // full OBU length: obu_header() + obu_size field + payload
    size_t length = 0;
    // bytes of the payload actually consumed by the payload parser
    size_t parsed_length = 0;

    // contents
    std::unique_ptr<struct Av1ObuHeaderParser::ObuHeaderState> obu_header;
    uint64_t obu_size = 0;
    // payloads (at most one is set, depending on obu_type)
    std::shared_ptr<struct Av1SequenceHeaderParser::SequenceHeaderState>
        sequence_header;
    // frame header (OBU_FRAME_HEADER, OBU_REDUNDANT_FRAME_HEADER, and
    // OBU_FRAME). A frame header OBU that is a copy of the previous one
    // (frame_header_copy()) shares it, and sets frame_header_copy.
    std::shared_ptr<struct Av1FrameHeaderParser::FrameHeaderState> frame_header;
    bool frame_header_copy = false;
    // tile group (OBU_TILE_GROUP and OBU_FRAME)
    std::unique_ptr<struct Av1TileGroupParser::TileGroupState> tile_group;
    // tile list (OBU_TILE_LIST)
    std::unique_ptr<struct Av1TileListParser::TileListState> tile_list;
    std::unique_ptr<struct Av1MetadataParser::MetadataState> metadata;
    // true if the payload syntax we parse for this obu_type was parsed:
    // empty payloads (temporal delimiter, padding) and payloads we do not
    // parse (reserved) count as parsed
    bool payload_parsed = false;
  };

  // Parse an OBU from the supplied buffer. If the OBU has no size field,
  // the OBU extends to the end of the buffer.
  static std::unique_ptr<ObuState> ParseObu(
      const uint8_t* data, size_t length,
      Av1BitstreamParserState* bitstream_parser_state,
      ParsingOptions parsing_options) noexcept;

 private:
  static bool ParseFrameObu(const uint8_t* payload, size_t payload_length,
                            BitBuffer* bit_buffer, ObuState* obu,
                            Av1BitstreamParserState* state) noexcept;
};

}  // namespace av1obu
