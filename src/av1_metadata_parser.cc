/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_metadata_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_common.h"

namespace av1obu {

// Parse the metadata OBU from the supplied buffer.
std::unique_ptr<Av1MetadataParser::MetadataState>
Av1MetadataParser::ParseMetadata(const uint8_t* data, size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseMetadata(&bit_buffer);
}

std::unique_ptr<Av1MetadataParser::MetadataState>
Av1MetadataParser::ParseMetadata(BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;

  // AV1 metadata_obu() parser.
  // Section 5.8.1 ("General metadata OBU syntax") of the AV1 spec.
  auto metadata = std::make_unique<MetadataState>();

  // metadata_type  leb128()
  if (!ReadLeb128(bit_buffer, metadata->metadata_type)) {
    return nullptr;
  }

  switch (metadata->metadata_type) {
    case METADATA_TYPE_HDR_CLL:
      // metadata_hdr_cll()
      // Section 5.8.2 ("Metadata high dynamic range content light level
      // syntax").
      // max_cll  f(16)
      if (!bit_buffer->ReadBits(16, metadata->max_cll)) {
        return nullptr;
      }
      // max_fall  f(16)
      if (!bit_buffer->ReadBits(16, metadata->max_fall)) {
        return nullptr;
      }
      break;

    case METADATA_TYPE_HDR_MDCV:
      // metadata_hdr_mdcv()
      // Section 5.8.3 ("Metadata high dynamic range mastering display color
      // volume syntax").
      for (uint32_t i = 0; i < 3; i++) {
        // primary_chromaticity_x[i]  f(16)
        if (!bit_buffer->ReadBits(16, bits_tmp)) {
          return nullptr;
        }
        metadata->primary_chromaticity_x.push_back(bits_tmp);
        // primary_chromaticity_y[i]  f(16)
        if (!bit_buffer->ReadBits(16, bits_tmp)) {
          return nullptr;
        }
        metadata->primary_chromaticity_y.push_back(bits_tmp);
      }
      // white_point_chromaticity_x  f(16)
      if (!bit_buffer->ReadBits(16, metadata->white_point_chromaticity_x)) {
        return nullptr;
      }
      // white_point_chromaticity_y  f(16)
      if (!bit_buffer->ReadBits(16, metadata->white_point_chromaticity_y)) {
        return nullptr;
      }
      // luminance_max  f(32)
      if (!bit_buffer->ReadBits(32, metadata->luminance_max)) {
        return nullptr;
      }
      // luminance_min  f(32)
      if (!bit_buffer->ReadBits(32, metadata->luminance_min)) {
        return nullptr;
      }
      break;

    case METADATA_TYPE_ITUT_T35:
      // metadata_itut_t35()
      // Section 5.8.4 ("Metadata ITUT T35 syntax").
      // itu_t_t35_country_code  f(8)
      if (!bit_buffer->ReadBits(8, metadata->itu_t_t35_country_code)) {
        return nullptr;
      }
      if (metadata->itu_t_t35_country_code == 0xFF) {
        // itu_t_t35_country_code_extension_byte  f(8)
        if (!bit_buffer->ReadBits(
                8, metadata->itu_t_t35_country_code_extension_byte)) {
          return nullptr;
        }
      }
      // itu_t_t35_payload_bytes: opaque, defined by the country code owner
      break;

    case METADATA_TYPE_SCALABILITY:
      report_unimplemented("metadata_scalability()", "metadata_obu()");
      break;

    case METADATA_TYPE_TIMECODE:
      report_unimplemented("metadata_timecode()", "metadata_obu()");
      break;

    default:
      // Section 6.7.1: "Decoders should ignore the entire OBU if they do
      // not understand the metadata_type." Unregistered user private
      // (6-31) and reserved types are not an error.
      break;
  }

  return metadata;
}

#ifdef FDUMP_DEFINE
void Av1MetadataParser::MetadataState::fdump(FILE* outfp,
                                             int indent_level) const {
  fprintf(outfp, "metadata_obu {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "metadata_type: %" PRIu64, metadata_type);

  switch (metadata_type) {
    case METADATA_TYPE_HDR_CLL:
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "max_cll: %" PRIu32, max_cll);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "max_fall: %" PRIu32, max_fall);
      break;

    case METADATA_TYPE_HDR_MDCV:
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "primary_chromaticity_x {");
      for (const uint32_t& v : primary_chromaticity_x) {
        fprintf(outfp, " %" PRIu32, v);
      }
      fprintf(outfp, " }");
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "primary_chromaticity_y {");
      for (const uint32_t& v : primary_chromaticity_y) {
        fprintf(outfp, " %" PRIu32, v);
      }
      fprintf(outfp, " }");
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "white_point_chromaticity_x: %" PRIu32,
              white_point_chromaticity_x);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "white_point_chromaticity_y: %" PRIu32,
              white_point_chromaticity_y);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "luminance_max: %" PRIu32, luminance_max);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "luminance_min: %" PRIu32, luminance_min);
      break;

    case METADATA_TYPE_ITUT_T35:
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "itu_t_t35_country_code: %" PRIu32,
              itu_t_t35_country_code);
      if (itu_t_t35_country_code == 0xFF) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "itu_t_t35_country_code_extension_byte: %" PRIu32,
                itu_t_t35_country_code_extension_byte);
      }
      break;

    case METADATA_TYPE_SCALABILITY:
      fdump_indent_level(outfp, indent_level);
      fdump_unimplemented(outfp, "metadata_scalability");
      break;

    case METADATA_TYPE_TIMECODE:
      fdump_indent_level(outfp, indent_level);
      fdump_unimplemented(outfp, "metadata_timecode");
      break;

    default:
      break;
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
