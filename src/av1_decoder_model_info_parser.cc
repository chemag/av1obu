/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_decoder_model_info_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_common.h"

namespace av1obu {

// Parse the decoder model info from the supplied buffer.
std::unique_ptr<Av1DecoderModelInfoParser::DecoderModelInfoState>
Av1DecoderModelInfoParser::ParseDecoderModelInfo(const uint8_t* data,
                                                 size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseDecoderModelInfo(&bit_buffer);
}

std::unique_ptr<Av1DecoderModelInfoParser::DecoderModelInfoState>
Av1DecoderModelInfoParser::ParseDecoderModelInfo(
    BitBuffer* bit_buffer) noexcept {
  // AV1 decoder_model_info() parser.
  // Section 5.5.4 ("Decoder model info syntax") of the AV1 spec.
  auto decoder_model_info = std::make_unique<DecoderModelInfoState>();

  // buffer_delay_length_minus_1  f(5)
  if (!bit_buffer->ReadBits(5,
                            decoder_model_info->buffer_delay_length_minus_1)) {
    return nullptr;
  }

  // num_units_in_decoding_tick  f(32)
  if (!bit_buffer->ReadBits(32,
                            decoder_model_info->num_units_in_decoding_tick)) {
    return nullptr;
  }
  // Section 6.4.4: "It is a requirement of bitstream conformance that
  // num_units_in_decoding_tick is greater than 0."
  if (decoder_model_info->num_units_in_decoding_tick == 0) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid num_units_in_decoding_tick: 0\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // buffer_removal_time_length_minus_1  f(5)
  if (!bit_buffer->ReadBits(
          5, decoder_model_info->buffer_removal_time_length_minus_1)) {
    return nullptr;
  }

  // frame_presentation_time_length_minus_1  f(5)
  if (!bit_buffer->ReadBits(
          5, decoder_model_info->frame_presentation_time_length_minus_1)) {
    return nullptr;
  }

  return decoder_model_info;
}

#ifdef FDUMP_DEFINE
void Av1DecoderModelInfoParser::DecoderModelInfoState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "decoder_model_info {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "buffer_delay_length_minus_1: %" PRIu32,
          buffer_delay_length_minus_1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "num_units_in_decoding_tick: %" PRIu32,
          num_units_in_decoding_tick);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "buffer_removal_time_length_minus_1: %" PRIu32,
          buffer_removal_time_length_minus_1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frame_presentation_time_length_minus_1: %" PRIu32,
          frame_presentation_time_length_minus_1);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
