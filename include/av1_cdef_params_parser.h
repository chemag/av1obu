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

// A class for parsing out the CDEF params of a frame header
// (`cdef_params()`, as defined in Section 5.9.19 of the AV1 spec).
class Av1CdefParamsParser {
 public:
  // The parsed state of the CDEF params.
  struct CdefParamsState {
    CdefParamsState() = default;
    ~CdefParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    CdefParamsState(const CdefParamsState&) = delete;
    CdefParamsState(CdefParamsState&&) = delete;
    CdefParamsState& operator=(const CdefParamsState&) = delete;
    CdefParamsState& operator=(CdefParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t NumPlanes = 3;
    uint32_t CodedLossless = 0;
    uint32_t allow_intrabc = 0;
    uint32_t enable_cdef = 0;

    // contents
    uint32_t cdef_damping_minus_3 = 0;
    uint32_t cdef_bits = 0;
    // the strengths as coded: a coded secondary strength of 3 means 4
    // (see GetCdefYSecStrength() and GetCdefUvSecStrength())
    std::vector<uint32_t> cdef_y_pri_strength;
    std::vector<uint32_t> cdef_y_sec_strength;
    std::vector<uint32_t> cdef_uv_pri_strength;
    std::vector<uint32_t> cdef_uv_sec_strength;

    // derived values
    uint32_t CdefDamping = 3;

    // helper functions
    // true if the syntax structure was read
    bool IsCoded() const noexcept {
      return !CodedLossless && !allow_intrabc && enable_cdef;
    }
    // secondary strengths, as used by the CDEF process: "if
    // (cdef_y_sec_strength[i] == 3) cdef_y_sec_strength[i] += 1"
    uint32_t GetCdefYSecStrength(size_t i) const noexcept {
      if (i >= cdef_y_sec_strength.size()) return 0;
      return cdef_y_sec_strength[i] + (cdef_y_sec_strength[i] == 3 ? 1 : 0);
    }
    uint32_t GetCdefUvSecStrength(size_t i) const noexcept {
      if (i >= cdef_uv_sec_strength.size()) return 0;
      return cdef_uv_sec_strength[i] + (cdef_uv_sec_strength[i] == 3 ? 1 : 0);
    }
  };

  // Parse the CDEF params from the supplied buffer.
  static std::unique_ptr<CdefParamsState> ParseCdefParams(
      const uint8_t* data, size_t length, uint32_t num_planes,
      uint32_t coded_lossless, uint32_t allow_intrabc,
      uint32_t enable_cdef) noexcept;
  static std::unique_ptr<CdefParamsState> ParseCdefParams(
      BitBuffer* bit_buffer, uint32_t num_planes, uint32_t coded_lossless,
      uint32_t allow_intrabc, uint32_t enable_cdef) noexcept;
};

}  // namespace av1obu
