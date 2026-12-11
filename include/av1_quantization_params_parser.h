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

// A class for parsing out the quantization params of a frame header
// (`quantization_params()`, as defined in Section 5.9.12 of the AV1 spec,
// including the `read_delta_q()` calls of Section 5.9.13).
class Av1QuantizationParamsParser {
 public:
  // The parsed state of the quantization params.
  struct QuantizationParamsState {
    QuantizationParamsState() = default;
    ~QuantizationParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    QuantizationParamsState(const QuantizationParamsState&) = delete;
    QuantizationParamsState(QuantizationParamsState&&) = delete;
    QuantizationParamsState& operator=(const QuantizationParamsState&) = delete;
    QuantizationParamsState& operator=(QuantizationParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t NumPlanes = 3;
    uint32_t separate_uv_delta_q = 0;

    // contents
    uint32_t base_q_idx = 0;
    // read_delta_q(): delta_coded, and delta_q when delta_coded is 1, for
    // each of DeltaQYDc, DeltaQUDc, DeltaQUAc, DeltaQVDc, and DeltaQVAc
    uint32_t delta_coded_y_dc = 0;
    int32_t delta_q_y_dc = 0;
    uint32_t diff_uv_delta = 0;
    uint32_t delta_coded_u_dc = 0;
    int32_t delta_q_u_dc = 0;
    uint32_t delta_coded_u_ac = 0;
    int32_t delta_q_u_ac = 0;
    uint32_t delta_coded_v_dc = 0;
    int32_t delta_q_v_dc = 0;
    uint32_t delta_coded_v_ac = 0;
    int32_t delta_q_v_ac = 0;
    uint32_t using_qmatrix = 0;
    uint32_t qm_y = 0;
    uint32_t qm_u = 0;
    uint32_t qm_v = 0;

    // derived values
    int32_t DeltaQYDc = 0;
    int32_t DeltaQUDc = 0;
    int32_t DeltaQUAc = 0;
    int32_t DeltaQVDc = 0;
    int32_t DeltaQVAc = 0;
  };

  // Parse the quantization params from the supplied buffer.
  static std::unique_ptr<QuantizationParamsState> ParseQuantizationParams(
      const uint8_t* data, size_t length, uint32_t num_planes,
      uint32_t separate_uv_delta_q) noexcept;
  static std::unique_ptr<QuantizationParamsState> ParseQuantizationParams(
      BitBuffer* bit_buffer, uint32_t num_planes,
      uint32_t separate_uv_delta_q) noexcept;

 private:
  // read_delta_q() (Section 5.9.13)
  static bool ReadDeltaQ(BitBuffer* bit_buffer, uint32_t& delta_coded,
                         int32_t& delta_q) noexcept;
};

}  // namespace av1obu
