/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_configuration_box_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <utility>

#include "av1_bitstream_parser.h"
#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_obu_parser.h"

namespace av1obu {

std::unique_ptr<Av1ConfigurationBoxParser::ConfigurationBoxState>
Av1ConfigurationBoxParser::ParseConfigurationBox(
    const uint8_t* data, size_t length,
    Av1BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  BitBuffer bit_buffer(data, length);

  // AV1CodecConfigurationRecord parser.
  // Section 2.3.3 ("AV1 Codec Configuration Box Syntax") of the AV1 ISOBMFF
  // binding spec.
  auto configuration_box = std::make_unique<ConfigurationBoxState>();

  // marker  f(1)
  if (!bit_buffer.ReadBits(1, configuration_box->marker)) {
    return nullptr;
  }
  // Section 2.3.4: "marker field MUST be set to 1."
  if (configuration_box->marker != 1) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid av1C marker: %" PRIu32 "\n",
            configuration_box->marker);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // version  f(7)
  if (!bit_buffer.ReadBits(7, configuration_box->version)) {
    return nullptr;
  }
  // Section 2.3.4: "version field indicates the version of the
  // AV1CodecConfigurationRecord. The value MUST be set to 1."
  if (configuration_box->version != 1) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid av1C version: %" PRIu32 "\n",
            configuration_box->version);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // seq_profile  f(3)
  if (!bit_buffer.ReadBits(3, configuration_box->seq_profile)) {
    return nullptr;
  }

  // seq_level_idx_0  f(5)
  if (!bit_buffer.ReadBits(5, configuration_box->seq_level_idx_0)) {
    return nullptr;
  }

  // seq_tier_0  f(1)
  if (!bit_buffer.ReadBits(1, configuration_box->seq_tier_0)) {
    return nullptr;
  }

  // high_bitdepth  f(1)
  if (!bit_buffer.ReadBits(1, configuration_box->high_bitdepth)) {
    return nullptr;
  }

  // twelve_bit  f(1)
  if (!bit_buffer.ReadBits(1, configuration_box->twelve_bit)) {
    return nullptr;
  }

  // monochrome  f(1)
  if (!bit_buffer.ReadBits(1, configuration_box->monochrome)) {
    return nullptr;
  }

  // chroma_subsampling_x  f(1)
  if (!bit_buffer.ReadBits(1, configuration_box->chroma_subsampling_x)) {
    return nullptr;
  }

  // chroma_subsampling_y  f(1)
  if (!bit_buffer.ReadBits(1, configuration_box->chroma_subsampling_y)) {
    return nullptr;
  }

  // chroma_sample_position  f(2)
  if (!bit_buffer.ReadBits(2, configuration_box->chroma_sample_position)) {
    return nullptr;
  }

  // reserved  f(3)
  if (!bit_buffer.ReadBits(3, configuration_box->reserved)) {
    return nullptr;
  }

  // initial_presentation_delay_present  f(1)
  if (!bit_buffer.ReadBits(
          1, configuration_box->initial_presentation_delay_present)) {
    return nullptr;
  }

  // initial_presentation_delay_minus_one  f(4) (or reserved  f(4))
  if (!bit_buffer.ReadBits(
          4, configuration_box->initial_presentation_delay_minus_one)) {
    return nullptr;
  }

  // configOBUs  f(8 * N)
  size_t config_obus_offset = get_current_offset(&bit_buffer);
  auto bitstream = Av1BitstreamParser::ParseBitstream(
      data + config_obus_offset, length - config_obus_offset,
      bitstream_parser_state, parsing_options);
  if (bitstream == nullptr || bitstream->unparsed_length > 0) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: cannot parse av1C configOBUs\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  for (auto& obu : bitstream->obus) {
    obu->offset += config_obus_offset;
    configuration_box->config_obus.push_back(std::move(obu));
  }

  return configuration_box;
}

#ifdef FDUMP_DEFINE
void Av1ConfigurationBoxParser::ConfigurationBoxState::fdump(
    FILE* outfp, int indent_level, ParsingOptions parsing_options) const {
  fprintf(outfp, "av1C {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "marker: %" PRIu32, marker);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "version: %" PRIu32, version);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "seq_profile: %" PRIu32, seq_profile);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "seq_level_idx_0: %" PRIu32, seq_level_idx_0);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "seq_tier_0: %" PRIu32, seq_tier_0);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "high_bitdepth: %" PRIu32, high_bitdepth);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "twelve_bit: %" PRIu32, twelve_bit);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "monochrome: %" PRIu32, monochrome);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "chroma_subsampling_x: %" PRIu32, chroma_subsampling_x);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "chroma_subsampling_y: %" PRIu32, chroma_subsampling_y);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "chroma_sample_position: %" PRIu32, chroma_sample_position);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "initial_presentation_delay_present: %" PRIu32,
          initial_presentation_delay_present);

  if (initial_presentation_delay_present) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "initial_presentation_delay_minus_one: %" PRIu32,
            initial_presentation_delay_minus_one);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "configOBUs {");
  indent_level = indent_level_incr(indent_level);
  for (const auto& obu : config_obus) {
    fdump_indent_level(outfp, indent_level);
    obu->fdump(outfp, indent_level, parsing_options);
  }
  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
