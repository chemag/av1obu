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

// A class for parsing out a metadata OBU (`metadata_obu()`, as defined in
// Section 5.8.1 of the AV1 spec). Supports the HDR metadata types
// (`metadata_hdr_cll()` and `metadata_hdr_mdcv()`), and the ITU-T T.35
// country code. Other metadata types are not parsed (yet).
class Av1MetadataParser {
 public:
  // The parsed state of the metadata OBU.
  struct MetadataState {
    MetadataState() = default;
    ~MetadataState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    MetadataState(const MetadataState&) = delete;
    MetadataState(MetadataState&&) = delete;
    MetadataState& operator=(const MetadataState&) = delete;
    MetadataState& operator=(MetadataState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint64_t metadata_type = 0;
    // metadata_hdr_cll() (Section 5.8.2)
    uint32_t max_cll = 0;
    uint32_t max_fall = 0;
    // metadata_hdr_mdcv() (Section 5.8.3)
    std::vector<uint32_t> primary_chromaticity_x;
    std::vector<uint32_t> primary_chromaticity_y;
    uint32_t white_point_chromaticity_x = 0;
    uint32_t white_point_chromaticity_y = 0;
    uint32_t luminance_max = 0;
    uint32_t luminance_min = 0;
    // metadata_itut_t35() (Section 5.8.4)
    uint32_t itu_t_t35_country_code = 0;
    uint32_t itu_t_t35_country_code_extension_byte = 0;
  };

  // Parse the metadata OBU from the supplied buffer.
  static std::unique_ptr<MetadataState> ParseMetadata(const uint8_t* data,
                                                      size_t length) noexcept;
  static std::unique_ptr<MetadataState> ParseMetadata(
      BitBuffer* bit_buffer) noexcept;
};

}  // namespace av1obu
