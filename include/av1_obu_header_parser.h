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

// A class for parsing out an OBU header (`obu_header()`, as defined in
// Section 5.3.2 of the AV1 spec), including the optional
// `obu_extension_header()` (Section 5.3.3).
class Av1ObuHeaderParser {
 public:
  // The parsed state of the OBU header.
  struct ObuHeaderState {
    ObuHeaderState() = default;
    ~ObuHeaderState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ObuHeaderState(const ObuHeaderState&) = delete;
    ObuHeaderState(ObuHeaderState&&) = delete;
    ObuHeaderState& operator=(const ObuHeaderState&) = delete;
    ObuHeaderState& operator=(ObuHeaderState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t obu_forbidden_bit = 0;
    uint32_t obu_type = 0;
    uint32_t obu_extension_flag = 0;
    uint32_t obu_has_size_field = 0;
    uint32_t obu_reserved_1bit = 0;
    // obu_extension_header()
    uint32_t temporal_id = 0;
    uint32_t spatial_id = 0;
    uint32_t extension_header_reserved_3bits = 0;
  };

  // Parse the OBU header from the supplied buffer.
  static std::unique_ptr<ObuHeaderState> ParseObuHeader(const uint8_t* data,
                                                        size_t length) noexcept;
  static std::unique_ptr<ObuHeaderState> ParseObuHeader(
      BitBuffer* bit_buffer) noexcept;
  // Get the OBU type from the first byte of an OBU (without a full parse).
  static bool GetObuType(const uint8_t* data, size_t length,
                         uint32_t& obu_type) noexcept;
};

}  // namespace av1obu
