/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_film_grain_params_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"

namespace av1obu {

namespace {
// Read num_points (point_value, point_scaling) pairs. Section 6.8.20: "If
// i is greater than 0, it is a requirement of bitstream conformance that
// point_y_value[ i ] is greater than point_y_value[ i - 1 ]" (and the same
// for cb and cr).
bool ReadScalingPoints(BitBuffer* bit_buffer, uint32_t num_points,
                       std::vector<uint32_t>& point_value,
                       std::vector<uint32_t>& point_scaling, const char* name) {
  for (uint32_t i = 0; i < num_points; i++) {
    uint32_t value;
    // point_*_value[i]  f(8)
    if (!bit_buffer->ReadBits(8, value)) {
      return false;
    }
    if (i > 0 && value <= point_value[i - 1]) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid film grain point_%s_value: not increasing\n",
              name);
#else
      (void)name;
#endif  // FPRINT_ERRORS
      return false;
    }
    point_value.push_back(value);
    // point_*_scaling[i]  f(8)
    if (!bit_buffer->ReadBits(8, value)) {
      return false;
    }
    point_scaling.push_back(value);
  }
  return true;
}

bool ReadArCoeffs(BitBuffer* bit_buffer, uint32_t num_pos,
                  std::vector<uint32_t>& ar_coeffs) {
  for (uint32_t i = 0; i < num_pos; i++) {
    // ar_coeffs_*_plus_128[i]  f(8)
    uint32_t value;
    if (!bit_buffer->ReadBits(8, value)) {
      return false;
    }
    ar_coeffs.push_back(value);
  }
  return true;
}
}  // namespace

// Parse the film grain params from the supplied buffer.
std::unique_ptr<Av1FilmGrainParamsParser::FilmGrainParamsState>
Av1FilmGrainParamsParser::ParseFilmGrainParams(
    const uint8_t* data, size_t length, uint32_t film_grain_params_present,
    uint32_t show_frame, uint32_t showable_frame, uint32_t frame_type,
    uint32_t mono_chrome, uint32_t subsampling_x, uint32_t subsampling_y,
    const Av1BitstreamParserState* bitstream_parser_state) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseFilmGrainParams(&bit_buffer, film_grain_params_present,
                              show_frame, showable_frame, frame_type,
                              mono_chrome, subsampling_x, subsampling_y,
                              bitstream_parser_state);
}

std::unique_ptr<Av1FilmGrainParamsParser::FilmGrainParamsState>
Av1FilmGrainParamsParser::ParseFilmGrainParams(
    BitBuffer* bit_buffer, uint32_t film_grain_params_present,
    uint32_t show_frame, uint32_t showable_frame, uint32_t frame_type,
    uint32_t mono_chrome, uint32_t subsampling_x, uint32_t subsampling_y,
    const Av1BitstreamParserState* bitstream_parser_state) noexcept {
  // AV1 film_grain_params() parser.
  // Section 5.9.30 ("Film grain params syntax") of the AV1 spec.
  auto fg = std::make_unique<FilmGrainParamsState>();

  // input parameters
  fg->film_grain_params_present = film_grain_params_present;
  fg->show_frame = show_frame;
  fg->showable_frame = showable_frame;
  fg->frame_type = frame_type;
  fg->mono_chrome = mono_chrome;
  fg->subsampling_x = subsampling_x;
  fg->subsampling_y = subsampling_y;

  if (!fg->IsCoded()) {
    // reset_grain_params(): all the syntax elements set to 0
    return fg;
  }

  // apply_grain  f(1)
  if (!bit_buffer->ReadBits(1, fg->apply_grain)) {
    return nullptr;
  }
  if (!fg->apply_grain) {
    // reset_grain_params()
    return fg;
  }

  // grain_seed  f(16)
  if (!bit_buffer->ReadBits(16, fg->grain_seed)) {
    return nullptr;
  }

  if (frame_type == INTER_FRAME) {
    // update_grain  f(1)
    if (!bit_buffer->ReadBits(1, fg->update_grain)) {
      return nullptr;
    }
  } else {
    fg->update_grain = 1;
  }

  if (!fg->update_grain) {
    // film_grain_params_ref_idx  f(3)
    if (!bit_buffer->ReadBits(3, fg->film_grain_params_ref_idx)) {
      return nullptr;
    }
    fg->coded_film_grain_params_ref_idx = fg->film_grain_params_ref_idx;
    // tempGrainSeed = grain_seed
    // load_grain_params( film_grain_params_ref_idx )
    // grain_seed = tempGrainSeed
    // (without the reference frame, e.g. with a fresh state, the coded
    // values are kept)
    if (bitstream_parser_state != nullptr) {
      const auto& ref =
          bitstream_parser_state->RefGrainParams[fg->film_grain_params_ref_idx];
      if (ref != nullptr) {
        uint32_t temp_grain_seed = fg->grain_seed;
        LoadGrainParams(*ref, fg.get());
        fg->grain_seed = temp_grain_seed;
      }
    }
    fg->loaded = true;
    return fg;
  }

  // num_y_points  f(4)
  if (!bit_buffer->ReadBits(4, fg->num_y_points)) {
    return nullptr;
  }
  // Section 6.8.20: "It is a requirement of bitstream conformance that
  // num_y_points is less than or equal to 14."
  if (fg->num_y_points > 14) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid num_y_points: %" PRIu32 "\n", fg->num_y_points);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  if (!ReadScalingPoints(bit_buffer, fg->num_y_points, fg->point_y_value,
                         fg->point_y_scaling, "y")) {
    return nullptr;
  }

  if (mono_chrome) {
    fg->chroma_scaling_from_luma = 0;
  } else {
    // chroma_scaling_from_luma  f(1)
    if (!bit_buffer->ReadBits(1, fg->chroma_scaling_from_luma)) {
      return nullptr;
    }
  }

  if (mono_chrome || fg->chroma_scaling_from_luma ||
      (subsampling_x == 1 && subsampling_y == 1 && fg->num_y_points == 0)) {
    fg->num_cb_points = 0;
    fg->num_cr_points = 0;
  } else {
    // num_cb_points  f(4)
    if (!bit_buffer->ReadBits(4, fg->num_cb_points)) {
      return nullptr;
    }
    // Section 6.8.20: "It is a requirement of bitstream conformance that
    // num_cb_points is less than or equal to 10." (and the same for cr)
    if (fg->num_cb_points > 10) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid num_cb_points: %" PRIu32 "\n",
              fg->num_cb_points);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    if (!ReadScalingPoints(bit_buffer, fg->num_cb_points, fg->point_cb_value,
                           fg->point_cb_scaling, "cb")) {
      return nullptr;
    }
    // num_cr_points  f(4)
    if (!bit_buffer->ReadBits(4, fg->num_cr_points)) {
      return nullptr;
    }
    if (fg->num_cr_points > 10) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid num_cr_points: %" PRIu32 "\n",
              fg->num_cr_points);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    if (!ReadScalingPoints(bit_buffer, fg->num_cr_points, fg->point_cr_value,
                           fg->point_cr_scaling, "cr")) {
      return nullptr;
    }
  }

  // grain_scaling_minus_8  f(2)
  if (!bit_buffer->ReadBits(2, fg->grain_scaling_minus_8)) {
    return nullptr;
  }
  // ar_coeff_lag  f(2)
  if (!bit_buffer->ReadBits(2, fg->ar_coeff_lag)) {
    return nullptr;
  }
  uint32_t num_pos_luma = 2 * fg->ar_coeff_lag * (fg->ar_coeff_lag + 1);
  uint32_t num_pos_chroma;
  if (fg->num_y_points) {
    num_pos_chroma = num_pos_luma + 1;
    if (!ReadArCoeffs(bit_buffer, num_pos_luma, fg->ar_coeffs_y_plus_128)) {
      return nullptr;
    }
  } else {
    num_pos_chroma = num_pos_luma;
  }
  if (fg->chroma_scaling_from_luma || fg->num_cb_points) {
    if (!ReadArCoeffs(bit_buffer, num_pos_chroma, fg->ar_coeffs_cb_plus_128)) {
      return nullptr;
    }
  }
  if (fg->chroma_scaling_from_luma || fg->num_cr_points) {
    if (!ReadArCoeffs(bit_buffer, num_pos_chroma, fg->ar_coeffs_cr_plus_128)) {
      return nullptr;
    }
  }
  // ar_coeff_shift_minus_6  f(2)
  if (!bit_buffer->ReadBits(2, fg->ar_coeff_shift_minus_6)) {
    return nullptr;
  }
  // grain_scale_shift  f(2)
  if (!bit_buffer->ReadBits(2, fg->grain_scale_shift)) {
    return nullptr;
  }
  if (fg->num_cb_points) {
    // cb_mult  f(8)
    if (!bit_buffer->ReadBits(8, fg->cb_mult)) {
      return nullptr;
    }
    // cb_luma_mult  f(8)
    if (!bit_buffer->ReadBits(8, fg->cb_luma_mult)) {
      return nullptr;
    }
    // cb_offset  f(9)
    if (!bit_buffer->ReadBits(9, fg->cb_offset)) {
      return nullptr;
    }
  }
  if (fg->num_cr_points) {
    // cr_mult  f(8)
    if (!bit_buffer->ReadBits(8, fg->cr_mult)) {
      return nullptr;
    }
    // cr_luma_mult  f(8)
    if (!bit_buffer->ReadBits(8, fg->cr_luma_mult)) {
      return nullptr;
    }
    // cr_offset  f(9)
    if (!bit_buffer->ReadBits(9, fg->cr_offset)) {
      return nullptr;
    }
  }
  // overlap_flag  f(1)
  if (!bit_buffer->ReadBits(1, fg->overlap_flag)) {
    return nullptr;
  }
  // clip_to_restricted_range  f(1)
  if (!bit_buffer->ReadBits(1, fg->clip_to_restricted_range)) {
    return nullptr;
  }

  return fg;
}

void Av1FilmGrainParamsParser::LoadGrainParams(
    const FilmGrainParamsState& src, FilmGrainParamsState* dst) noexcept {
  dst->apply_grain = src.apply_grain;
  dst->grain_seed = src.grain_seed;
  dst->update_grain = src.update_grain;
  dst->film_grain_params_ref_idx = src.film_grain_params_ref_idx;
  dst->num_y_points = src.num_y_points;
  dst->point_y_value = src.point_y_value;
  dst->point_y_scaling = src.point_y_scaling;
  dst->chroma_scaling_from_luma = src.chroma_scaling_from_luma;
  dst->num_cb_points = src.num_cb_points;
  dst->point_cb_value = src.point_cb_value;
  dst->point_cb_scaling = src.point_cb_scaling;
  dst->num_cr_points = src.num_cr_points;
  dst->point_cr_value = src.point_cr_value;
  dst->point_cr_scaling = src.point_cr_scaling;
  dst->grain_scaling_minus_8 = src.grain_scaling_minus_8;
  dst->ar_coeff_lag = src.ar_coeff_lag;
  dst->ar_coeffs_y_plus_128 = src.ar_coeffs_y_plus_128;
  dst->ar_coeffs_cb_plus_128 = src.ar_coeffs_cb_plus_128;
  dst->ar_coeffs_cr_plus_128 = src.ar_coeffs_cr_plus_128;
  dst->ar_coeff_shift_minus_6 = src.ar_coeff_shift_minus_6;
  dst->grain_scale_shift = src.grain_scale_shift;
  dst->cb_mult = src.cb_mult;
  dst->cb_luma_mult = src.cb_luma_mult;
  dst->cb_offset = src.cb_offset;
  dst->cr_mult = src.cr_mult;
  dst->cr_luma_mult = src.cr_luma_mult;
  dst->cr_offset = src.cr_offset;
  dst->overlap_flag = src.overlap_flag;
  dst->clip_to_restricted_range = src.clip_to_restricted_range;
}

#ifdef FDUMP_DEFINE
void Av1FilmGrainParamsParser::FilmGrainParamsState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "film_grain_params {");
  indent_level = indent_level_incr(indent_level);

  if (IsCoded() && loaded) {
    // the coded syntax elements of a frame that loads its params
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "apply_grain: 1");
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "grain_seed: %" PRIu32, grain_seed);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "update_grain: 0");
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "film_grain_params_ref_idx: %" PRIu32,
            coded_film_grain_params_ref_idx);
  } else if (IsCoded()) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "apply_grain: %" PRIu32, apply_grain);
  }

  if (IsCoded() && !loaded && apply_grain) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "grain_seed: %" PRIu32, grain_seed);
    if (frame_type == INTER_FRAME) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "update_grain: %" PRIu32, update_grain);
    }
    {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "num_y_points: %" PRIu32, num_y_points);
      if (num_y_points > 0) {
        fdump_uint32_array(outfp, indent_level, "point_y_value",
                           point_y_value.data(), point_y_value.size());
        fdump_uint32_array(outfp, indent_level, "point_y_scaling",
                           point_y_scaling.data(), point_y_scaling.size());
      }
      if (!mono_chrome) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "chroma_scaling_from_luma: %" PRIu32,
                chroma_scaling_from_luma);
      }
      if (!(mono_chrome || chroma_scaling_from_luma ||
            (subsampling_x == 1 && subsampling_y == 1 && num_y_points == 0))) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "num_cb_points: %" PRIu32, num_cb_points);
        if (num_cb_points > 0) {
          fdump_uint32_array(outfp, indent_level, "point_cb_value",
                             point_cb_value.data(), point_cb_value.size());
          fdump_uint32_array(outfp, indent_level, "point_cb_scaling",
                             point_cb_scaling.data(), point_cb_scaling.size());
        }
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "num_cr_points: %" PRIu32, num_cr_points);
        if (num_cr_points > 0) {
          fdump_uint32_array(outfp, indent_level, "point_cr_value",
                             point_cr_value.data(), point_cr_value.size());
          fdump_uint32_array(outfp, indent_level, "point_cr_scaling",
                             point_cr_scaling.data(), point_cr_scaling.size());
        }
      }
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "grain_scaling_minus_8: %" PRIu32, grain_scaling_minus_8);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ar_coeff_lag: %" PRIu32, ar_coeff_lag);
      if (!ar_coeffs_y_plus_128.empty()) {
        fdump_uint32_array(outfp, indent_level, "ar_coeffs_y_plus_128",
                           ar_coeffs_y_plus_128.data(),
                           ar_coeffs_y_plus_128.size());
      }
      if (!ar_coeffs_cb_plus_128.empty()) {
        fdump_uint32_array(outfp, indent_level, "ar_coeffs_cb_plus_128",
                           ar_coeffs_cb_plus_128.data(),
                           ar_coeffs_cb_plus_128.size());
      }
      if (!ar_coeffs_cr_plus_128.empty()) {
        fdump_uint32_array(outfp, indent_level, "ar_coeffs_cr_plus_128",
                           ar_coeffs_cr_plus_128.data(),
                           ar_coeffs_cr_plus_128.size());
      }
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ar_coeff_shift_minus_6: %" PRIu32,
              ar_coeff_shift_minus_6);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "grain_scale_shift: %" PRIu32, grain_scale_shift);
      if (num_cb_points) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "cb_mult: %" PRIu32, cb_mult);
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "cb_luma_mult: %" PRIu32, cb_luma_mult);
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "cb_offset: %" PRIu32, cb_offset);
      }
      if (num_cr_points) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "cr_mult: %" PRIu32, cr_mult);
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "cr_luma_mult: %" PRIu32, cr_luma_mult);
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "cr_offset: %" PRIu32, cr_offset);
      }
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "overlap_flag: %" PRIu32, overlap_flag);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "clip_to_restricted_range: %" PRIu32,
              clip_to_restricted_range);
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
