/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

// A class for parsing out a color config (`color_config()`, as defined in
// Section 5.5.2 of the AV1 spec).
class Av1ColorConfigParser {
 public:
  // The parsed state of the color config.
  struct ColorConfigState {
    ColorConfigState() = default;
    ~ColorConfigState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ColorConfigState(const ColorConfigState&) = delete;
    ColorConfigState(ColorConfigState&&) = delete;
    ColorConfigState& operator=(const ColorConfigState&) = delete;
    ColorConfigState& operator=(ColorConfigState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t seq_profile = 0;

    // contents
    uint32_t high_bitdepth = 0;
    uint32_t twelve_bit = 0;
    uint32_t mono_chrome = 0;
    uint32_t color_description_present_flag = 0;
    uint32_t color_primaries = CP_UNSPECIFIED;
    uint32_t transfer_characteristics = TC_UNSPECIFIED;
    uint32_t matrix_coefficients = MC_UNSPECIFIED;
    uint32_t color_range = 0;
    uint32_t subsampling_x = 0;
    uint32_t subsampling_y = 0;
    uint32_t chroma_sample_position = CSP_UNKNOWN;
    uint32_t separate_uv_delta_q = 0;

    // derived values
    uint32_t BitDepth = 8;
    uint32_t NumPlanes = 3;

    // helper functions
    // chroma format as in H264/H265 chroma_format_idc: 0 (4:0:0, monochrome),
    // 1 (4:2:0), 2 (4:2:2), or 3 (4:4:4)
    uint32_t GetChromaFormatIdc() const noexcept;
  };

  // Parse the color config from the supplied buffer.
  static std::unique_ptr<ColorConfigState> ParseColorConfig(
      const uint8_t* data, size_t length, uint32_t seq_profile) noexcept;
  static std::unique_ptr<ColorConfigState> ParseColorConfig(
      BitBuffer* bit_buffer, uint32_t seq_profile) noexcept;
};

}  // namespace av1obu
