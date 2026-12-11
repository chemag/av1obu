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
// Section 5.8.1 of the AV1 spec). Supports the registered metadata types:
// `metadata_itut_t35()` (country code only: the payload is opaque),
// `metadata_hdr_cll()`, `metadata_hdr_mdcv()`, `metadata_scalability()`
// (with `scalability_structure()`), and `metadata_timecode()`.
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
    // metadata_hdr_cll() (Section 5.8.3)
    uint32_t max_cll = 0;
    uint32_t max_fall = 0;
    // metadata_hdr_mdcv() (Section 5.8.4)
    std::vector<uint32_t> primary_chromaticity_x;
    std::vector<uint32_t> primary_chromaticity_y;
    uint32_t white_point_chromaticity_x = 0;
    uint32_t white_point_chromaticity_y = 0;
    uint32_t luminance_max = 0;
    uint32_t luminance_min = 0;
    // metadata_itut_t35() (Section 5.8.2)
    uint32_t itu_t_t35_country_code = 0;
    uint32_t itu_t_t35_country_code_extension_byte = 0;
    // metadata_scalability() (Section 5.8.5)
    uint32_t scalability_mode_idc = 0;
    // scalability_structure() (Section 5.8.6), when scalability_mode_idc
    // is SCALABILITY_SS
    uint32_t spatial_layers_cnt_minus_1 = 0;
    uint32_t spatial_layer_dimensions_present_flag = 0;
    uint32_t spatial_layer_description_present_flag = 0;
    uint32_t temporal_group_description_present_flag = 0;
    uint32_t scalability_structure_reserved_3bits = 0;
    std::vector<uint32_t> spatial_layer_max_width;
    std::vector<uint32_t> spatial_layer_max_height;
    std::vector<uint32_t> spatial_layer_ref_id;
    uint32_t temporal_group_size = 0;
    std::vector<uint32_t> temporal_group_temporal_id;
    std::vector<uint32_t> temporal_group_temporal_switching_up_point_flag;
    std::vector<uint32_t> temporal_group_spatial_switching_up_point_flag;
    std::vector<uint32_t> temporal_group_ref_cnt;
    std::vector<std::vector<uint32_t>> temporal_group_ref_pic_diff;
    // metadata_timecode() (Section 5.8.7)
    uint32_t counting_type = 0;
    uint32_t full_timestamp_flag = 0;
    uint32_t discontinuity_flag = 0;
    uint32_t cnt_dropped_flag = 0;
    uint32_t n_frames = 0;
    uint32_t seconds_flag = 0;
    uint32_t seconds_value = 0;
    uint32_t minutes_flag = 0;
    uint32_t minutes_value = 0;
    uint32_t hours_flag = 0;
    uint32_t hours_value = 0;
    uint32_t time_offset_length = 0;
    uint32_t time_offset_value = 0;
  };

  // Parse the metadata OBU from the supplied buffer.
  static std::unique_ptr<MetadataState> ParseMetadata(const uint8_t* data,
                                                      size_t length) noexcept;
  static std::unique_ptr<MetadataState> ParseMetadata(
      BitBuffer* bit_buffer) noexcept;

 private:
  // metadata_scalability() (Section 5.8.5) and metadata_timecode()
  // (Section 5.8.7)
  static bool ParseMetadataScalability(BitBuffer* bit_buffer,
                                       MetadataState* metadata) noexcept;
  static bool ParseMetadataTimecode(BitBuffer* bit_buffer,
                                    MetadataState* metadata) noexcept;
};

}  // namespace av1obu
