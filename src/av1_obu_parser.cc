/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_obu_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_frame_header_parser.h"
#include "av1_metadata_parser.h"
#include "av1_obu_header_parser.h"
#include "av1_sequence_header_parser.h"
#include "av1_tile_group_parser.h"
#include "av1_tile_list_parser.h"

namespace av1obu {

// frame_header_obu() (Section 5.9.1), and for OBU_FRAME, frame_obu()
// (Section 5.10): the frame header, byte_alignment(), and the tile group.
bool Av1ObuParser::ParseFrameObu(const uint8_t* payload, size_t payload_length,
                                 BitBuffer* bit_buffer, ObuState* obu,
                                 Av1BitstreamParserState* state) noexcept {
  if (state == nullptr) {
    return false;
  }
  uint32_t obu_type = obu->obu_header->obu_type;

  if (state->SeenFrameHeader == 1) {
    // frame_header_copy(): Section 6.8.1: "It is a requirement of
    // bitstream conformance that a sequence of frame header OBUs for the
    // same frame are identical". Check the bits against the last header.
    const auto& frame_header = state->frame_header;
    if (frame_header == nullptr) {
      return false;
    }
    size_t bits = frame_header->header_size_bits;
    const std::vector<uint8_t>& bytes = state->frame_header_bytes;
    bool identical = (bits <= 8 * payload_length) && (bytes.size() * 8 >= bits);
    for (size_t i = 0; identical && i < bits / 8; i++) {
      identical = (payload[i] == bytes[i]);
    }
    if (identical && (bits % 8) != 0) {
      uint8_t mask = static_cast<uint8_t>(0xffU << (8U - (bits % 8U)));
      identical = ((payload[bits / 8] & mask) == (bytes[bits / 8] & mask));
    }
    if (!identical) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "error: frame header copy differs from the frame header\n");
#endif  // FPRINT_ERRORS
      return false;
    }
    if (!bit_buffer->ConsumeBits(bits)) {
      return false;
    }
    obu->frame_header = frame_header;
    obu->frame_header_copy = true;

  } else {
    state->SeenFrameHeader = 1;
    std::shared_ptr<Av1FrameHeaderParser::FrameHeaderState> frame_header =
        Av1FrameHeaderParser::ParseFrameHeader(bit_buffer, state,
                                               obu->obu_header->temporal_id,
                                               obu->obu_header->spatial_id);
    if (frame_header == nullptr) {
      state->SeenFrameHeader = 0;
      return false;
    }
    obu->frame_header = frame_header;
    if (frame_header->show_existing_frame) {
      // decode_frame_wrapup()
      state->SeenFrameHeader = 0;
      // Section 6.10: OBU_FRAME carries a frame with show_existing_frame
      // equal to 0
      if (obu_type == OBU_FRAME) {
#ifdef FPRINT_ERRORS
        fprintf(stderr, "error: OBU_FRAME with show_existing_frame\n");
#endif  // FPRINT_ERRORS
        return false;
      }
    } else {
      state->TileNum = 0;
      state->SeenFrameHeader = 1;
      state->frame_header = frame_header;
      size_t num_bytes = (frame_header->header_size_bits + 7) / 8;
      state->frame_header_bytes.assign(payload, payload + num_bytes);
    }
  }

  if (obu_type != OBU_FRAME) {
    return true;
  }
  // frame_obu(): byte_alignment(), then tile_group_obu(sz)
  if (!byte_alignment(bit_buffer)) {
    return false;
  }
  if (bit_buffer->RemainingBitCount() == 0) {
    // The large scale tile camera frame header of the libaom lightfield
    // example is an OBU_FRAME with no tile group (its tiles come in tile
    // list OBUs). A tile group needs at least one byte (Section 5.11.1:
    // tile data for at least one tile), so accept the frame header alone.
    return true;
  }
  obu->tile_group = Av1TileGroupParser::ParseTileGroup(
      bit_buffer, obu->frame_header.get(), state);
  return (obu->tile_group != nullptr);
}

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
          bitstream_parser_state->sequence_header = std::move(sequence_header);
        }
      }
      break;
    }

    case OBU_FRAME_HEADER:
    case OBU_REDUNDANT_FRAME_HEADER:
    case OBU_FRAME:
      obu->payload_parsed =
          ParseFrameObu(payload, payload_length, &payload_bit_buffer, obu.get(),
                        bitstream_parser_state);
      break;

    case OBU_TILE_GROUP: {
      // tile_group_obu() of the last frame header
      const Av1FrameHeaderParser::FrameHeaderState* frame_header = nullptr;
      if (bitstream_parser_state != nullptr &&
          bitstream_parser_state->SeenFrameHeader) {
        frame_header = bitstream_parser_state->frame_header.get();
      }
      obu->tile_group = Av1TileGroupParser::ParseTileGroup(
          &payload_bit_buffer, frame_header, bitstream_parser_state);
      obu->payload_parsed = (obu->tile_group != nullptr);
      break;
    }

    case OBU_TILE_LIST:
      obu->tile_list = Av1TileListParser::ParseTileList(&payload_bit_buffer);
      obu->payload_parsed = (obu->tile_list != nullptr);
      break;

    case OBU_METADATA:
      obu->metadata = Av1MetadataParser::ParseMetadata(&payload_bit_buffer);
      obu->payload_parsed = (obu->metadata != nullptr);
      break;

    case OBU_TEMPORAL_DELIMITER:
      // temporal_delimiter_obu(): SeenFrameHeader = 0
      if (bitstream_parser_state != nullptr) {
        bitstream_parser_state->SeenFrameHeader = 0;
      }
      obu->payload_parsed = true;
      break;

    case OBU_PADDING:
      // padding_obu(): obu_padding_length bytes, to be ignored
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

  if (frame_header_copy) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_header_copy: 1");
  } else if (frame_header != nullptr) {
    fdump_indent_level(outfp, indent_level);
    frame_header->fdump(outfp, indent_level);
  }

  if (tile_group != nullptr) {
    fdump_indent_level(outfp, indent_level);
    tile_group->fdump(outfp, indent_level);
  }

  if (tile_list != nullptr) {
    fdump_indent_level(outfp, indent_level);
    tile_list->fdump(outfp, indent_level);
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
