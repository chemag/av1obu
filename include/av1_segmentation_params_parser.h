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

// A class for parsing out the segmentation params of a frame header
// (`segmentation_params()`, as defined in Section 5.9.14 of the AV1 spec).
class Av1SegmentationParamsParser {
 public:
  // Segmentation_Feature_Bits[], Segmentation_Feature_Signed[], and
  // Segmentation_Feature_Max[] (Section 5.9.14)
  static const uint32_t kSegmentationFeatureBits[kSegLvlMax];
  static const uint32_t kSegmentationFeatureSigned[kSegLvlMax];
  static const int32_t kSegmentationFeatureMax[kSegLvlMax];

  // The parsed state of the segmentation params.
  struct SegmentationParamsState {
    SegmentationParamsState() = default;
    ~SegmentationParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SegmentationParamsState(const SegmentationParamsState&) = delete;
    SegmentationParamsState(SegmentationParamsState&&) = delete;
    SegmentationParamsState& operator=(const SegmentationParamsState&) = delete;
    SegmentationParamsState& operator=(SegmentationParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t primary_ref_frame = kPrimaryRefNone;

    // contents
    uint32_t segmentation_enabled = 0;
    uint32_t segmentation_update_map = 0;
    uint32_t segmentation_temporal_update = 0;
    uint32_t segmentation_update_data = 0;
    // feature_enabled[i][j] and feature_value[i][j], as coded (only valid
    // if segmentation_update_data is 1; feature_value is the value before
    // clipping)
    SegmentationFeatureArray feature_enabled = {};
    SegmentationFeatureArray feature_value = {};

    // derived values
    // FeatureEnabled[i][j] and FeatureData[i][j]: the coded (and clipped)
    // values, or the ones loaded from the primary reference frame
    // (load_previous()), or 0 (setup_past_independence())
    SegmentationFeatureArray FeatureEnabled = {};
    SegmentationFeatureArray FeatureData = {};
    uint32_t SegIdPreSkip = 0;
    uint32_t LastActiveSegId = 0;

    // helper functions
    // seg_feature_active_idx() (Section 5.11.14)
    bool SegFeatureActiveIdx(uint32_t idx, uint32_t feature) const noexcept {
      return segmentation_enabled && idx < kMaxSegments &&
             feature < kSegLvlMax && FeatureEnabled[idx][feature];
    }
  };

  // Parse the segmentation params from the supplied buffer.
  // prev_feature_enabled and prev_feature_data are the FeatureEnabled and
  // FeatureData values before the syntax structure: all zeros after
  // setup_past_independence(), or the saved values of the primary
  // reference frame after load_previous().
  static std::unique_ptr<SegmentationParamsState> ParseSegmentationParams(
      const uint8_t* data, size_t length, uint32_t primary_ref_frame,
      const SegmentationFeatureArray& prev_feature_enabled,
      const SegmentationFeatureArray& prev_feature_data) noexcept;
  static std::unique_ptr<SegmentationParamsState> ParseSegmentationParams(
      BitBuffer* bit_buffer, uint32_t primary_ref_frame,
      const SegmentationFeatureArray& prev_feature_enabled,
      const SegmentationFeatureArray& prev_feature_data) noexcept;
};

}  // namespace av1obu
