/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_segmentation_params_parser.h"

#include <stdio.h>

#include <algorithm>
#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_common.h"

namespace av1obu {

const uint32_t
    Av1SegmentationParamsParser::kSegmentationFeatureBits[kSegLvlMax] = {
        8, 6, 6, 6, 6, 3, 0, 0};
const uint32_t
    Av1SegmentationParamsParser::kSegmentationFeatureSigned[kSegLvlMax] = {
        1, 1, 1, 1, 1, 0, 0, 0};
const int32_t Av1SegmentationParamsParser::kSegmentationFeatureMax[kSegLvlMax] =
    {255,
     static_cast<int32_t>(kMaxLoopFilter),
     static_cast<int32_t>(kMaxLoopFilter),
     static_cast<int32_t>(kMaxLoopFilter),
     static_cast<int32_t>(kMaxLoopFilter),
     7,
     0,
     0};

// Parse the segmentation params from the supplied buffer.
std::unique_ptr<Av1SegmentationParamsParser::SegmentationParamsState>
Av1SegmentationParamsParser::ParseSegmentationParams(
    const uint8_t* data, size_t length, uint32_t primary_ref_frame,
    const SegmentationFeatureArray& prev_feature_enabled,
    const SegmentationFeatureArray& prev_feature_data) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseSegmentationParams(&bit_buffer, primary_ref_frame,
                                 prev_feature_enabled, prev_feature_data);
}

std::unique_ptr<Av1SegmentationParamsParser::SegmentationParamsState>
Av1SegmentationParamsParser::ParseSegmentationParams(
    BitBuffer* bit_buffer, uint32_t primary_ref_frame,
    const SegmentationFeatureArray& prev_feature_enabled,
    const SegmentationFeatureArray& prev_feature_data) noexcept {
  // AV1 segmentation_params() parser.
  // Section 5.9.14 ("Segmentation params syntax") of the AV1 spec.
  auto segmentation_params = std::make_unique<SegmentationParamsState>();

  // input parameters
  segmentation_params->primary_ref_frame = primary_ref_frame;
  segmentation_params->FeatureEnabled = prev_feature_enabled;
  segmentation_params->FeatureData = prev_feature_data;

  // segmentation_enabled  f(1)
  if (!bit_buffer->ReadBits(1, segmentation_params->segmentation_enabled)) {
    return nullptr;
  }

  if (segmentation_params->segmentation_enabled == 1) {
    if (primary_ref_frame == kPrimaryRefNone) {
      segmentation_params->segmentation_update_map = 1;
      segmentation_params->segmentation_temporal_update = 0;
      segmentation_params->segmentation_update_data = 1;
    } else {
      // segmentation_update_map  f(1)
      if (!bit_buffer->ReadBits(1,
                                segmentation_params->segmentation_update_map)) {
        return nullptr;
      }
      if (segmentation_params->segmentation_update_map == 1) {
        // segmentation_temporal_update  f(1)
        if (!bit_buffer->ReadBits(
                1, segmentation_params->segmentation_temporal_update)) {
          return nullptr;
        }
      }
      // segmentation_update_data  f(1)
      if (!bit_buffer->ReadBits(
              1, segmentation_params->segmentation_update_data)) {
        return nullptr;
      }
    }
    if (segmentation_params->segmentation_update_data == 1) {
      for (uint32_t i = 0; i < kMaxSegments; i++) {
        for (uint32_t j = 0; j < kSegLvlMax; j++) {
          int32_t feature_value = 0;
          // feature_enabled  f(1)
          uint32_t feature_enabled;
          if (!bit_buffer->ReadBits(1, feature_enabled)) {
            return nullptr;
          }
          segmentation_params->feature_enabled[i][j] =
              static_cast<int32_t>(feature_enabled);
          segmentation_params->FeatureEnabled[i][j] =
              static_cast<int32_t>(feature_enabled);
          int32_t clipped_value = 0;
          if (feature_enabled == 1) {
            uint32_t bits_to_read = kSegmentationFeatureBits[j];
            int32_t limit = kSegmentationFeatureMax[j];
            if (kSegmentationFeatureSigned[j] == 1) {
              // feature_value  su(1+bitsToRead)
              if (!ReadSu(bit_buffer, 1 + bits_to_read, feature_value)) {
                return nullptr;
              }
              clipped_value = std::max(-limit, std::min(limit, feature_value));
            } else {
              // feature_value  f(bitsToRead)
              uint32_t value;
              if (!ReadF(bit_buffer, bits_to_read, value)) {
                return nullptr;
              }
              feature_value = static_cast<int32_t>(value);
              clipped_value = std::max(0, std::min(limit, feature_value));
            }
          }
          segmentation_params->feature_value[i][j] = feature_value;
          segmentation_params->FeatureData[i][j] = clipped_value;
        }
      }
    }
  } else {
    for (uint32_t i = 0; i < kMaxSegments; i++) {
      for (uint32_t j = 0; j < kSegLvlMax; j++) {
        segmentation_params->FeatureEnabled[i][j] = 0;
        segmentation_params->FeatureData[i][j] = 0;
      }
    }
  }

  segmentation_params->SegIdPreSkip = 0;
  segmentation_params->LastActiveSegId = 0;
  for (uint32_t i = 0; i < kMaxSegments; i++) {
    for (uint32_t j = 0; j < kSegLvlMax; j++) {
      if (segmentation_params->FeatureEnabled[i][j]) {
        segmentation_params->LastActiveSegId = i;
        if (j >= kSegLvlRefFrame) {
          segmentation_params->SegIdPreSkip = 1;
        }
      }
    }
  }

  return segmentation_params;
}

#ifdef FDUMP_DEFINE
void Av1SegmentationParamsParser::SegmentationParamsState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "segmentation_params {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "segmentation_enabled: %" PRIu32, segmentation_enabled);

  if (segmentation_enabled) {
    if (primary_ref_frame != kPrimaryRefNone) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "segmentation_update_map: %" PRIu32,
              segmentation_update_map);
      if (segmentation_update_map) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "segmentation_temporal_update: %" PRIu32,
                segmentation_temporal_update);
      }
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "segmentation_update_data: %" PRIu32,
              segmentation_update_data);
    }
    if (segmentation_update_data) {
      char name[64];
      for (uint32_t i = 0; i < kMaxSegments; i++) {
        snprintf(name, sizeof(name), "feature_enabled[%" PRIu32 "]", i);
        fdump_int32_array(outfp, indent_level, name, feature_enabled[i].data(),
                          feature_enabled[i].size());
      }
      // feature_value is only coded for the enabled features with bits
      for (uint32_t i = 0; i < kMaxSegments; i++) {
        for (uint32_t j = 0; j < kSegLvlMax; j++) {
          if (feature_enabled[i][j] && kSegmentationFeatureBits[j] > 0) {
            fdump_indent_level(outfp, indent_level);
            fprintf(outfp, "feature_value[%" PRIu32 "][%" PRIu32 "]: %" PRId32,
                    i, j, feature_value[i][j]);
          }
        }
      }
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
