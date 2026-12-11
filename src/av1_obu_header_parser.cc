/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_obu_header_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_common.h"

namespace av1obu {

// Parse the OBU header from the supplied buffer.
std::unique_ptr<Av1ObuHeaderParser::ObuHeaderState>
Av1ObuHeaderParser::ParseObuHeader(const uint8_t* data,
                                   size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseObuHeader(&bit_buffer);
}

bool Av1ObuHeaderParser::GetObuType(const uint8_t* data, size_t length,
                                    uint32_t& obu_type) noexcept {
  BitBuffer bit_buffer(data, length);
  auto obu_header = ParseObuHeader(&bit_buffer);
  if (obu_header == nullptr) {
    return false;
  }
  obu_type = obu_header->obu_type;
  return true;
}

std::unique_ptr<Av1ObuHeaderParser::ObuHeaderState>
Av1ObuHeaderParser::ParseObuHeader(BitBuffer* bit_buffer) noexcept {
  // AV1 obu_header() parser.
  // Section 5.3.2 ("OBU header syntax") of the AV1 spec.
  auto obu_header = std::make_unique<ObuHeaderState>();

  // obu_forbidden_bit  f(1)
  if (!bit_buffer->ReadBits(1, obu_header->obu_forbidden_bit)) {
    return nullptr;
  }
  // Section 6.2.2: "obu_forbidden_bit must be set to 0."
  if (obu_header->obu_forbidden_bit != 0) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid obu_forbidden_bit: %" PRIu32 "\n",
            obu_header->obu_forbidden_bit);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // obu_type  f(4)
  if (!bit_buffer->ReadBits(4, obu_header->obu_type)) {
    return nullptr;
  }

  // obu_extension_flag  f(1)
  if (!bit_buffer->ReadBits(1, obu_header->obu_extension_flag)) {
    return nullptr;
  }

  // obu_has_size_field  f(1)
  if (!bit_buffer->ReadBits(1, obu_header->obu_has_size_field)) {
    return nullptr;
  }

  // obu_reserved_1bit  f(1)
  if (!bit_buffer->ReadBits(1, obu_header->obu_reserved_1bit)) {
    return nullptr;
  }

  if (obu_header->obu_extension_flag == 1) {
    // obu_extension_header()
    // Section 5.3.3 ("OBU extension header syntax").
    // temporal_id  f(3)
    if (!bit_buffer->ReadBits(3, obu_header->temporal_id)) {
      return nullptr;
    }

    // spatial_id  f(2)
    if (!bit_buffer->ReadBits(2, obu_header->spatial_id)) {
      return nullptr;
    }

    // extension_header_reserved_3bits  f(3)
    if (!bit_buffer->ReadBits(3, obu_header->extension_header_reserved_3bits)) {
      return nullptr;
    }
  }

  return obu_header;
}

#ifdef FDUMP_DEFINE
void Av1ObuHeaderParser::ObuHeaderState::fdump(FILE* outfp,
                                               int indent_level) const {
  fprintf(outfp, "obu_header {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "obu_forbidden_bit: %" PRIu32, obu_forbidden_bit);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "obu_type: %" PRIu32, obu_type);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "obu_extension_flag: %" PRIu32, obu_extension_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "obu_has_size_field: %" PRIu32, obu_has_size_field);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "obu_reserved_1bit: %" PRIu32, obu_reserved_1bit);

  if (obu_extension_flag == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "temporal_id: %" PRIu32, temporal_id);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "spatial_id: %" PRIu32, spatial_id);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "extension_header_reserved_3bits: %" PRIu32,
            extension_header_reserved_3bits);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
