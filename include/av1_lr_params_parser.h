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

// A class for parsing out the loop restoration params of a frame header
// (`lr_params()`, as defined in Section 5.9.20 of the AV1 spec).
class Av1LrParamsParser {
 public:
  // Remap_Lr_Type[] (Section 6.10.15)
  static const uint32_t kRemapLrType[4];

  // The parsed state of the loop restoration params.
  struct LrParamsState {
    LrParamsState() = default;
    ~LrParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    LrParamsState(const LrParamsState&) = delete;
    LrParamsState(LrParamsState&&) = delete;
    LrParamsState& operator=(const LrParamsState&) = delete;
    LrParamsState& operator=(LrParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t NumPlanes = 3;
    uint32_t AllLossless = 0;
    uint32_t allow_intrabc = 0;
    uint32_t enable_restoration = 0;
    uint32_t use_128x128_superblock = 0;
    uint32_t subsampling_x = 0;
    uint32_t subsampling_y = 0;

    // contents
    std::array<uint32_t, kMaxNumPlanes> lr_type = {};
    // lr_unit_shift after the increments of the syntax structure (Section
    // 5.9.20: "lr_unit_shift++" with 128x128 superblocks, "lr_unit_shift
    // += lr_unit_extra_shift" otherwise)
    uint32_t lr_unit_shift = 0;
    uint32_t lr_unit_extra_shift = 0;
    uint32_t lr_uv_shift = 0;

    // derived values
    std::array<uint32_t, kMaxNumPlanes> FrameRestorationType = {};
    uint32_t UsesLr = 0;
    uint32_t usesChromaLr = 0;
    std::array<uint32_t, kMaxNumPlanes> LoopRestorationSize = {};

    // helper functions
    // true if the syntax structure was read
    bool IsCoded() const noexcept {
      return !AllLossless && !allow_intrabc && enable_restoration;
    }
  };

  // Parse the loop restoration params from the supplied buffer.
  static std::unique_ptr<LrParamsState> ParseLrParams(
      const uint8_t* data, size_t length, uint32_t num_planes,
      uint32_t all_lossless, uint32_t allow_intrabc,
      uint32_t enable_restoration, uint32_t use_128x128_superblock,
      uint32_t subsampling_x, uint32_t subsampling_y) noexcept;
  static std::unique_ptr<LrParamsState> ParseLrParams(
      BitBuffer* bit_buffer, uint32_t num_planes, uint32_t all_lossless,
      uint32_t allow_intrabc, uint32_t enable_restoration,
      uint32_t use_128x128_superblock, uint32_t subsampling_x,
      uint32_t subsampling_y) noexcept;
};

}  // namespace av1obu
