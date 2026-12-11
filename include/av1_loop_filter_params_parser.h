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

// A class for parsing out the loop filter params of a frame header
// (`loop_filter_params()`, as defined in Section 5.9.11 of the AV1 spec).
class Av1LoopFilterParamsParser {
 public:
  // The parsed state of the loop filter params.
  struct LoopFilterParamsState {
    LoopFilterParamsState() = default;
    ~LoopFilterParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    LoopFilterParamsState(const LoopFilterParamsState&) = delete;
    LoopFilterParamsState(LoopFilterParamsState&&) = delete;
    LoopFilterParamsState& operator=(const LoopFilterParamsState&) = delete;
    LoopFilterParamsState& operator=(LoopFilterParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t NumPlanes = 3;
    uint32_t CodedLossless = 0;
    uint32_t allow_intrabc = 0;

    // contents
    std::array<uint32_t, 4> loop_filter_level = {};
    uint32_t loop_filter_sharpness = 0;
    uint32_t loop_filter_delta_enabled = 0;
    uint32_t loop_filter_delta_update = 0;
    std::array<uint32_t, kTotalRefsPerFrame> update_ref_delta = {};
    std::array<uint32_t, 2> update_mode_delta = {};
    // the deltas after the syntax structure: the coded values where
    // update_ref_delta (update_mode_delta) is 1, the values loaded before
    // the syntax structure otherwise (Section 6.8.10)
    LoopFilterRefDeltasArray loop_filter_ref_deltas = {};
    LoopFilterModeDeltasArray loop_filter_mode_deltas = {};

    // helper functions
    // true if the syntax structure was read (not skipped because of
    // CodedLossless or allow_intrabc)
    bool IsCoded() const noexcept { return !CodedLossless && !allow_intrabc; }
  };

  // Parse the loop filter params from the supplied buffer.
  // prev_ref_deltas and prev_mode_deltas are the loop filter deltas
  // before the syntax structure: the setup_past_independence() defaults,
  // or the values saved with the primary reference frame (load_previous()).
  static std::unique_ptr<LoopFilterParamsState> ParseLoopFilterParams(
      const uint8_t* data, size_t length, uint32_t num_planes,
      uint32_t coded_lossless, uint32_t allow_intrabc,
      const LoopFilterRefDeltasArray& prev_ref_deltas,
      const LoopFilterModeDeltasArray& prev_mode_deltas) noexcept;
  static std::unique_ptr<LoopFilterParamsState> ParseLoopFilterParams(
      BitBuffer* bit_buffer, uint32_t num_planes, uint32_t coded_lossless,
      uint32_t allow_intrabc, const LoopFilterRefDeltasArray& prev_ref_deltas,
      const LoopFilterModeDeltasArray& prev_mode_deltas) noexcept;
};

}  // namespace av1obu
