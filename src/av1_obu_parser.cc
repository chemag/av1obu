/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_obu_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_frame_header_parser.h"
#include "av1_metadata_parser.h"
#include "av1_obu_header_parser.h"
#include "av1_sequence_header_parser.h"

namespace av1obu {

std::unique_ptr<Av1ObuParser::ObuState> Av1ObuParser::ParseObu(
    const uint8_t* data, size_t length,
    Av1BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  (void)parsing_options;
  BitBuffer bit_buffer(data, length);

  // AV1 open_bitstream_unit() parser.
  // Section 5.3.1 ("General OBU syntax") of the AV1 spec.
  auto obu = std::make_unique<ObuState>();

  // obu_header()
  obu->obu_header = Av1ObuHeaderParser::ParseObuHeader(&bit_buffer);
  if (obu->obu_header == nullptr) {
    return nullptr;
  }

  if (obu->obu_header->obu_has_size_field) {
    // obu_size  leb128()
    if (!ReadLeb128(&bit_buffer, obu->obu_size)) {
      return nullptr;
    }
  } else {
    // obu_size = sz - 1 - obu_extension_flag
    size_t header_length = 1 + obu->obu_header->obu_extension_flag;
    if (length < header_length) {
      return nullptr;
    }
    obu->obu_size = length - header_length;
  }

  // the header (and the size field) are byte-aligned
  size_t payload_offset = get_current_offset(&bit_buffer);
  if (obu->obu_size > length - payload_offset) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid obu_size: %" PRIu64 " (only %zu bytes left in buffer)\n",
            obu->obu_size, length - payload_offset);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  size_t payload_length = static_cast<size_t>(obu->obu_size);
  obu->length = payload_offset + payload_length;

  // parse the payload in its own bit buffer, so that a payload parser
  // cannot read past the OBU end
  const uint8_t* payload = data + payload_offset;
  BitBuffer payload_bit_buffer(payload, payload_length);

  switch (obu->obu_header->obu_type) {
    case OBU_SEQUENCE_HEADER: {
      std::shared_ptr<Av1SequenceHeaderParser::SequenceHeaderState>
          sequence_header =
              Av1SequenceHeaderParser::ParseSequenceHeader(&payload_bit_buffer);
      if (sequence_header != nullptr) {
        obu->sequence_header = sequence_header;
        obu->payload_parsed = true;
        if (bitstream_parser_state != nullptr) {
          bitstream_parser_state->sequence_header = sequence_header;
        }
      }
      break;
    }

    case OBU_FRAME_HEADER:
    case OBU_REDUNDANT_FRAME_HEADER:
    case OBU_FRAME: {
      // frame_obu() starts with frame_header_obu(). A redundant frame header
      // is a bit-exact copy of the frame header (frame_header_copy()).
      const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header =
          (bitstream_parser_state != nullptr)
              ? bitstream_parser_state->sequence_header.get()
              : nullptr;
      obu->frame_header = Av1FrameHeaderParser::ParseFrameHeader(
          &payload_bit_buffer, sequence_header);
      obu->payload_parsed = (obu->frame_header != nullptr);
      break;
    }

    case OBU_METADATA:
      obu->metadata = Av1MetadataParser::ParseMetadata(&payload_bit_buffer);
      obu->payload_parsed = (obu->metadata != nullptr);
      break;

    case OBU_TEMPORAL_DELIMITER:
      // temporal_delimiter_obu(): empty
    case OBU_PADDING:
      // padding_obu(): obu_padding_length bytes, to be ignored
    case OBU_TILE_GROUP:
    case OBU_TILE_LIST:
      // tile data: not parsed, as h264nal/h265nal do not parse slice data
    default:
      // Section 6.2.2: "Reserved OBUs should be ignored by the decoder."
      obu->payload_parsed = true;
      break;
  }

  obu->parsed_length = get_current_offset(&payload_bit_buffer);
  return obu;
}

#ifdef FDUMP_DEFINE
void Av1ObuParser::ObuState::fdump(FILE* outfp, int indent_level,
                                   ParsingOptions parsing_options) const {
  fprintf(outfp, "obu {");
  indent_level = indent_level_incr(indent_level);

  if (parsing_options.add_offset) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "offset: 0x%08zx", offset);
  }

  if (parsing_options.add_length) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "length: %zu", length);
  }

  if (parsing_options.add_parsed_length) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "parsed_length: %zu", parsed_length);
  }

  fdump_indent_level(outfp, indent_level);
  obu_header->fdump(outfp, indent_level);

  if (obu_header->obu_has_size_field) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "obu_size: %" PRIu64, obu_size);
  }

  if (sequence_header != nullptr) {
    fdump_indent_level(outfp, indent_level);
    sequence_header->fdump(outfp, indent_level);
  }

  if (frame_header != nullptr) {
    fdump_indent_level(outfp, indent_level);
    frame_header->fdump(outfp, indent_level);
  }

  if (metadata != nullptr) {
    fdump_indent_level(outfp, indent_level);
    metadata->fdump(outfp, indent_level);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
