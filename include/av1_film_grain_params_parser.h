/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1BitstreamParserState;

// A class for parsing out the film grain params of a frame header
// (`film_grain_params()`, as defined in Section 5.9.30 of the AV1 spec).
class Av1FilmGrainParamsParser {
 public:
  // The parsed state of the film grain params.
  struct FilmGrainParamsState {
    FilmGrainParamsState() = default;
    ~FilmGrainParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    FilmGrainParamsState(const FilmGrainParamsState&) = delete;
    FilmGrainParamsState(FilmGrainParamsState&&) = delete;
    FilmGrainParamsState& operator=(const FilmGrainParamsState&) = delete;
    FilmGrainParamsState& operator=(FilmGrainParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t film_grain_params_present = 0;
    uint32_t show_frame = 0;
    uint32_t showable_frame = 0;
    uint32_t frame_type = 0;
    uint32_t mono_chrome = 0;
    uint32_t subsampling_x = 0;
    uint32_t subsampling_y = 0;

    // contents
    // When the coded update_grain is 0, load_grain_params() (Section
    // 6.8.20) sets all the fields to the ones of the reference frame
    // (including apply_grain, update_grain, and film_grain_params_ref_idx)
    // except grain_seed, and loaded is true: the coded
    // film_grain_params_ref_idx is then in coded_film_grain_params_ref_idx
    // (and the coded apply_grain and update_grain were 1 and 0).
    uint32_t apply_grain = 0;
    uint32_t grain_seed = 0;
    uint32_t update_grain = 0;
    uint32_t film_grain_params_ref_idx = 0;
    uint32_t num_y_points = 0;
    std::vector<uint32_t> point_y_value;
    std::vector<uint32_t> point_y_scaling;
    uint32_t chroma_scaling_from_luma = 0;
    uint32_t num_cb_points = 0;
    std::vector<uint32_t> point_cb_value;
    std::vector<uint32_t> point_cb_scaling;
    uint32_t num_cr_points = 0;
    std::vector<uint32_t> point_cr_value;
    std::vector<uint32_t> point_cr_scaling;
    uint32_t grain_scaling_minus_8 = 0;
    uint32_t ar_coeff_lag = 0;
    std::vector<uint32_t> ar_coeffs_y_plus_128;
    std::vector<uint32_t> ar_coeffs_cb_plus_128;
    std::vector<uint32_t> ar_coeffs_cr_plus_128;
    uint32_t ar_coeff_shift_minus_6 = 0;
    uint32_t grain_scale_shift = 0;
    uint32_t cb_mult = 0;
    uint32_t cb_luma_mult = 0;
    uint32_t cb_offset = 0;
    uint32_t cr_mult = 0;
    uint32_t cr_luma_mult = 0;
    uint32_t cr_offset = 0;
    uint32_t overlap_flag = 0;
    uint32_t clip_to_restricted_range = 0;

    // derived values
    // true if the parameters were loaded from a reference frame
    bool loaded = false;
    uint32_t coded_film_grain_params_ref_idx = 0;

    // helper functions
    // true if the syntax structure was read
    bool IsCoded() const noexcept {
      return film_grain_params_present && (show_frame || showable_frame);
    }
  };

  // Parse the film grain params from the supplied buffer. The bitstream
  // parser state (which can be nullptr) supplies the film grain params of
  // the reference frames, for load_grain_params().
  static std::unique_ptr<FilmGrainParamsState> ParseFilmGrainParams(
      const uint8_t* data, size_t length, uint32_t film_grain_params_present,
      uint32_t show_frame, uint32_t showable_frame, uint32_t frame_type,
      uint32_t mono_chrome, uint32_t subsampling_x, uint32_t subsampling_y,
      const Av1BitstreamParserState* bitstream_parser_state) noexcept;
  static std::unique_ptr<FilmGrainParamsState> ParseFilmGrainParams(
      BitBuffer* bit_buffer, uint32_t film_grain_params_present,
      uint32_t show_frame, uint32_t showable_frame, uint32_t frame_type,
      uint32_t mono_chrome, uint32_t subsampling_x, uint32_t subsampling_y,
      const Av1BitstreamParserState* bitstream_parser_state) noexcept;

  // load_grain_params(): copy all the film grain syntax elements (the
  // caller restores grain_seed)
  static void LoadGrainParams(const FilmGrainParamsState& src,
                              FilmGrainParamsState* dst) noexcept;
};

}  // namespace av1obu
