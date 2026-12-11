/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_color_config_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_common.h"

namespace av1obu {

// Parse the color config from the supplied buffer.
std::unique_ptr<Av1ColorConfigParser::ColorConfigState>
Av1ColorConfigParser::ParseColorConfig(const uint8_t* data, size_t length,
                                       uint32_t seq_profile) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseColorConfig(&bit_buffer, seq_profile);
}

std::unique_ptr<Av1ColorConfigParser::ColorConfigState>
Av1ColorConfigParser::ParseColorConfig(BitBuffer* bit_buffer,
                                       uint32_t seq_profile) noexcept {
  // AV1 color_config() parser.
  // Section 5.5.2 ("Color config syntax") of the AV1 spec.
  auto color_config = std::make_unique<ColorConfigState>();

  // input parameters
  color_config->seq_profile = seq_profile;
  // Section 6.4.1: "seq_profile: Values 3-7 are reserved."
  if (seq_profile > 2) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid seq_profile: %" PRIu32 "\n", seq_profile);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // high_bitdepth  f(1)
  if (!bit_buffer->ReadBits(1, color_config->high_bitdepth)) {
    return nullptr;
  }

  if (seq_profile == 2 && color_config->high_bitdepth) {
    // twelve_bit  f(1)
    if (!bit_buffer->ReadBits(1, color_config->twelve_bit)) {
      return nullptr;
    }
    color_config->BitDepth = color_config->twelve_bit ? 12 : 10;
  } else {
    color_config->BitDepth = color_config->high_bitdepth ? 10 : 8;
  }

  if (seq_profile == 1) {
    color_config->mono_chrome = 0;
  } else {
    // mono_chrome  f(1)
    if (!bit_buffer->ReadBits(1, color_config->mono_chrome)) {
      return nullptr;
    }
  }
  color_config->NumPlanes = color_config->mono_chrome ? 1 : 3;

  // color_description_present_flag  f(1)
  if (!bit_buffer->ReadBits(1, color_config->color_description_present_flag)) {
    return nullptr;
  }

  if (color_config->color_description_present_flag) {
    // color_primaries  f(8)
    if (!bit_buffer->ReadBits(8, color_config->color_primaries)) {
      return nullptr;
    }

    // transfer_characteristics  f(8)
    if (!bit_buffer->ReadBits(8, color_config->transfer_characteristics)) {
      return nullptr;
    }

    // matrix_coefficients  f(8)
    if (!bit_buffer->ReadBits(8, color_config->matrix_coefficients)) {
      return nullptr;
    }
  } else {
    color_config->color_primaries = CP_UNSPECIFIED;
    color_config->transfer_characteristics = TC_UNSPECIFIED;
    color_config->matrix_coefficients = MC_UNSPECIFIED;
  }

  if (color_config->mono_chrome) {
    // color_range  f(1)
    if (!bit_buffer->ReadBits(1, color_config->color_range)) {
      return nullptr;
    }
    color_config->subsampling_x = 1;
    color_config->subsampling_y = 1;
    color_config->chroma_sample_position = CSP_UNKNOWN;
    color_config->separate_uv_delta_q = 0;
    return color_config;

  } else if (color_config->color_primaries == CP_BT_709 &&
             color_config->transfer_characteristics == TC_SRGB &&
             color_config->matrix_coefficients == MC_IDENTITY) {
    color_config->color_range = 1;
    color_config->subsampling_x = 0;
    color_config->subsampling_y = 0;

  } else {
    // color_range  f(1)
    if (!bit_buffer->ReadBits(1, color_config->color_range)) {
      return nullptr;
    }
    if (seq_profile == 0) {
      color_config->subsampling_x = 1;
      color_config->subsampling_y = 1;
    } else if (seq_profile == 1) {
      color_config->subsampling_x = 0;
      color_config->subsampling_y = 0;
    } else {
      if (color_config->BitDepth == 12) {
        // subsampling_x  f(1)
        if (!bit_buffer->ReadBits(1, color_config->subsampling_x)) {
          return nullptr;
        }
        if (color_config->subsampling_x) {
          // subsampling_y  f(1)
          if (!bit_buffer->ReadBits(1, color_config->subsampling_y)) {
            return nullptr;
          }
        } else {
          color_config->subsampling_y = 0;
        }
      } else {
        color_config->subsampling_x = 1;
        color_config->subsampling_y = 0;
      }
    }
    if (color_config->subsampling_x && color_config->subsampling_y) {
      // chroma_sample_position  f(2)
      if (!bit_buffer->ReadBits(2, color_config->chroma_sample_position)) {
        return nullptr;
      }
    }
  }

  // separate_uv_delta_q  f(1)
  if (!bit_buffer->ReadBits(1, color_config->separate_uv_delta_q)) {
    return nullptr;
  }

  return color_config;
}

uint32_t Av1ColorConfigParser::ColorConfigState::GetChromaFormatIdc()
    const noexcept {
  if (mono_chrome) {
    return 0;
  }
  if (subsampling_x && subsampling_y) {
    return 1;
  }
  if (subsampling_x) {
    return 2;
  }
  return 3;
}

#ifdef FDUMP_DEFINE
void Av1ColorConfigParser::ColorConfigState::fdump(FILE* outfp,
                                                   int indent_level) const {
  fprintf(outfp, "color_config {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "high_bitdepth: %" PRIu32, high_bitdepth);

  if (seq_profile == 2 && high_bitdepth) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "twelve_bit: %" PRIu32, twelve_bit);
  }

  if (seq_profile != 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "mono_chrome: %" PRIu32, mono_chrome);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "color_description_present_flag: %" PRIu32,
          color_description_present_flag);

  if (color_description_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "color_primaries: %" PRIu32, color_primaries);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "transfer_characteristics: %" PRIu32,
            transfer_characteristics);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "matrix_coefficients: %" PRIu32, matrix_coefficients);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "color_range: %" PRIu32, color_range);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "subsampling_x: %" PRIu32, subsampling_x);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "subsampling_y: %" PRIu32, subsampling_y);

  bool is_srgb =
      (color_primaries == CP_BT_709 && transfer_characteristics == TC_SRGB &&
       matrix_coefficients == MC_IDENTITY);
  if (!mono_chrome && !is_srgb && subsampling_x && subsampling_y) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "chroma_sample_position: %" PRIu32, chroma_sample_position);
  }

  if (!mono_chrome) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "separate_uv_delta_q: %" PRIu32, separate_uv_delta_q);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "BitDepth: %" PRIu32, BitDepth);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "NumPlanes: %" PRIu32, NumPlanes);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
