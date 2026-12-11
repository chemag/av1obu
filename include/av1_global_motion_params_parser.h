/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <array>
#include <memory>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

// A class for parsing out the global motion params of a frame header
// (`global_motion_params()`, as defined in Section 5.9.24 of the AV1 spec,
// with `read_global_param()` and the subexp decoding of Sections 5.9.25 to
// 5.9.29).
class Av1GlobalMotionParamsParser {
 public:
  // The parsed state of the global motion params.
  struct GlobalMotionParamsState {
    GlobalMotionParamsState() = default;
    ~GlobalMotionParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    GlobalMotionParamsState(const GlobalMotionParamsState&) = delete;
    GlobalMotionParamsState(GlobalMotionParamsState&&) = delete;
    GlobalMotionParamsState& operator=(const GlobalMotionParamsState&) = delete;
    GlobalMotionParamsState& operator=(GlobalMotionParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t FrameIsIntra = 0;
    uint32_t allow_high_precision_mv = 0;
    // PrevGmParams (setup_past_independence() or load_previous())
    GmParamsArray PrevGmParams = {};

    // contents (indexed by ref = LAST_FRAME..ALTREF_FRAME; entry 0 is
    // unused)
    std::array<uint32_t, kTotalRefsPerFrame> is_global = {};
    std::array<uint32_t, kTotalRefsPerFrame> is_rot_zoom = {};
    std::array<uint32_t, kTotalRefsPerFrame> is_translation = {};
    // the values returned by decode_subexp() for each parameter read by
    // read_global_param(), before the recentering around PrevGmParams
    std::array<std::array<uint32_t, kNumGmParams>, kTotalRefsPerFrame>
        subexp_value = {};

    // derived values
    std::array<uint32_t, kTotalRefsPerFrame> GmType = {};
    GmParamsArray gm_params = {};
  };

  // Parse the global motion params from the supplied buffer.
  static std::unique_ptr<GlobalMotionParamsState> ParseGlobalMotionParams(
      const uint8_t* data, size_t length, uint32_t frame_is_intra,
      uint32_t allow_high_precision_mv,
      const GmParamsArray& prev_gm_params) noexcept;
  static std::unique_ptr<GlobalMotionParamsState> ParseGlobalMotionParams(
      BitBuffer* bit_buffer, uint32_t frame_is_intra,
      uint32_t allow_high_precision_mv,
      const GmParamsArray& prev_gm_params) noexcept;

 private:
  // read_global_param() (Section 5.9.25)
  static bool ReadGlobalParam(BitBuffer* bit_buffer, uint32_t type,
                              uint32_t ref, uint32_t idx,
                              GlobalMotionParamsState* gm) noexcept;
  // decode_subexp() (Section 5.9.28)
  static bool DecodeSubexp(BitBuffer* bit_buffer, uint32_t num_syms,
                           uint32_t& value) noexcept;
};

}  // namespace av1obu
