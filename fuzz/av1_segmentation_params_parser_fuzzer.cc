/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// av1_segmentation_params_parser_unittest.cc.
// Do not edit directly.

#include "av1_segmentation_params_parser.h"
#include "av1_common.h"
#include "rtc_common.h"


// libfuzzer infra to test the fuzz target
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  // the code below is copied verbatim out of a unit test, where it sits
  // inside "namespace av1obu", and so refers to the project's types
  // unqualified. This entry point cannot: it has to be extern "C" at
  // global scope. Pull the namespace in rather than qualifying each name,
  // which would mean keeping a list of them here.
  using namespace av1obu;  // NOLINT(build/namespaces)
  // a test with no fuzzer::conv markers converts to an empty body
  (void)data;
  (void)size;
  {
  // setup_past_independence(): no features
  const SegmentationFeatureArray prev_feature_enabled = {};
  const SegmentationFeatureArray prev_feature_data = {};
  auto segmentation_params =
      Av1SegmentationParamsParser::ParseSegmentationParams(
          data, size, kPrimaryRefNone, prev_feature_enabled,
          prev_feature_data);
  }
  {
  // load_previous(): the features saved with the primary reference frame
  SegmentationFeatureArray prev_feature_enabled = {};
  SegmentationFeatureArray prev_feature_data = {};
  const int32_t alt_q[kMaxSegments] = {-60, -39, -22, -6, 0, 7, 15, 23};
  for (uint32_t i = 0; i < kMaxSegments; i++) {
    prev_feature_enabled[i][kSegLvlAltQ] = 1;
    prev_feature_data[i][kSegLvlAltQ] = alt_q[i];
  }
  auto segmentation_params =
      Av1SegmentationParamsParser::ParseSegmentationParams(
          data, size, /* primary_ref_frame */ 1,
          prev_feature_enabled, prev_feature_data);
  }
  return 0;
}
