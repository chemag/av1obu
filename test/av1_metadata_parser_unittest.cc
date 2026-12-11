/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_metadata_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1MetadataParserTest : public ::testing::Test {
 public:
  Av1MetadataParserTest() {}
  ~Av1MetadataParserTest() override {}
};

TEST_F(Av1MetadataParserTest, TestSampleHdrCll) {
  // metadata_obu (SVT-AV1 --content-light 1000,400)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x01, 0x03, 0xe8, 0x01, 0x90, 0x80};

  // fuzzer::conv: begin
  auto metadata = Av1MetadataParser::ParseMetadata(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(metadata != nullptr);

  EXPECT_EQ(METADATA_TYPE_HDR_CLL, metadata->metadata_type);
  EXPECT_EQ(1000, metadata->max_cll);
  EXPECT_EQ(400, metadata->max_fall);
}

TEST_F(Av1MetadataParserTest, TestSampleHdrMdcv) {
  // metadata_obu (SVT-AV1 --mastering-display, BT.2020 primaries, D65,
  // 1000/0.0001 cd/m2)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x02, 0xae, 0x14, 0x51, 0xec, 0x43, 0xd7, 0xb0,
      0xa4, 0x26, 0x66, 0x0f, 0x5c, 0x50, 0x0d, 0x54,
      0x39, 0x00, 0x03, 0xe8, 0x00, 0x00, 0x00, 0x00,
      0x02, 0x80
      // clang-format on
  };

  // fuzzer::conv: begin
  auto metadata = Av1MetadataParser::ParseMetadata(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(metadata != nullptr);

  EXPECT_EQ(METADATA_TYPE_HDR_MDCV, metadata->metadata_type);
  EXPECT_THAT(metadata->primary_chromaticity_x,
              ::testing::ElementsAreArray({44564, 17367, 9830}));
  EXPECT_THAT(metadata->primary_chromaticity_y,
              ::testing::ElementsAreArray({20972, 45220, 3932}));
  EXPECT_EQ(20493, metadata->white_point_chromaticity_x);
  EXPECT_EQ(21561, metadata->white_point_chromaticity_y);
  // 0.24 fixed point
  EXPECT_EQ(256000, metadata->luminance_max);
  // 0.14 fixed point
  EXPECT_EQ(2, metadata->luminance_min);
}

TEST_F(Av1MetadataParserTest, TestSampleItutT35) {
  // metadata_obu (ITU-T T.35, United States, then an opaque payload)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x04, 0xb5, 0x00, 0x3c, 0x00, 0x01, 0x04, 0x80};

  // fuzzer::conv: begin
  auto metadata = Av1MetadataParser::ParseMetadata(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(metadata != nullptr);

  EXPECT_EQ(METADATA_TYPE_ITUT_T35, metadata->metadata_type);
  EXPECT_EQ(0xb5, metadata->itu_t_t35_country_code);
}

TEST_F(Av1MetadataParserTest, TestSampleScalability) {
  // metadata_obu (scalability, SCALABILITY_SS: 2 spatial layers with
  // dimensions and reference ids, and a temporal group of 2), built by
  // media/ivf_utils.py (no encoder writes it): the first metadata OBU of
  // media/av1.metadata.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x03, 0x0e, 0x78, 0x00, 0x58, 0x00, 0x48, 0x00,
      0xb0, 0x00, 0x90, 0xff, 0x00, 0x02, 0x11, 0x01,
      0x3a, 0x01, 0x02, 0x80
      // clang-format on
  };

  // fuzzer::conv: begin
  auto metadata = Av1MetadataParser::ParseMetadata(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(metadata != nullptr);

  EXPECT_EQ(METADATA_TYPE_SCALABILITY, metadata->metadata_type);
  EXPECT_EQ(kScalabilitySs, metadata->scalability_mode_idc);
  EXPECT_EQ(1, metadata->spatial_layers_cnt_minus_1);
  EXPECT_EQ(1, metadata->spatial_layer_dimensions_present_flag);
  EXPECT_EQ(1, metadata->spatial_layer_description_present_flag);
  EXPECT_EQ(1, metadata->temporal_group_description_present_flag);
  EXPECT_EQ(0, metadata->scalability_structure_reserved_3bits);
  // spatial_layers_cnt_minus_1 + 1 layers
  EXPECT_THAT(metadata->spatial_layer_max_width,
              ::testing::ElementsAreArray({88, 176}));
  EXPECT_THAT(metadata->spatial_layer_max_height,
              ::testing::ElementsAreArray({72, 144}));
  EXPECT_THAT(metadata->spatial_layer_ref_id,
              ::testing::ElementsAreArray({255, 0}));
  EXPECT_EQ(2, metadata->temporal_group_size);
  EXPECT_THAT(metadata->temporal_group_temporal_id,
              ::testing::ElementsAreArray({0, 1}));
  EXPECT_THAT(metadata->temporal_group_temporal_switching_up_point_flag,
              ::testing::ElementsAreArray({1, 1}));
  EXPECT_THAT(metadata->temporal_group_spatial_switching_up_point_flag,
              ::testing::ElementsAreArray({0, 1}));
  EXPECT_THAT(metadata->temporal_group_ref_cnt,
              ::testing::ElementsAreArray({1, 2}));
  ASSERT_EQ(2, metadata->temporal_group_ref_pic_diff.size());
  EXPECT_THAT(metadata->temporal_group_ref_pic_diff[0],
              ::testing::ElementsAreArray({1}));
  EXPECT_THAT(metadata->temporal_group_ref_pic_diff[1],
              ::testing::ElementsAreArray({1, 2}));
}

TEST_F(Av1MetadataParserTest, TestSampleTimecodeFull) {
  // metadata_obu (timecode with a full timestamp, 01:05:30 frame 7),
  // built by media/ivf_utils.py: the second metadata OBU of
  // media/av1.metadata.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x05, 0x04, 0x03, 0xbc, 0x28, 0x41};

  // fuzzer::conv: begin
  auto metadata = Av1MetadataParser::ParseMetadata(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(metadata != nullptr);

  EXPECT_EQ(METADATA_TYPE_TIMECODE, metadata->metadata_type);
  EXPECT_EQ(0, metadata->counting_type);
  EXPECT_EQ(1, metadata->full_timestamp_flag);
  EXPECT_EQ(0, metadata->discontinuity_flag);
  EXPECT_EQ(0, metadata->cnt_dropped_flag);
  EXPECT_EQ(7, metadata->n_frames);
  EXPECT_EQ(30, metadata->seconds_value);
  EXPECT_EQ(5, metadata->minutes_value);
  EXPECT_EQ(1, metadata->hours_value);
  EXPECT_EQ(0, metadata->time_offset_length);
}

TEST_F(Av1MetadataParserTest, TestSampleTimecodePartial) {
  // metadata_obu (timecode without a full timestamp: seconds and minutes
  // only, plus a 10-bit time offset), built by media/ivf_utils.py: the
  // third metadata OBU of media/av1.metadata.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x05, 0x23, 0x96, 0x7b, 0x80, 0x54, 0x03};

  // fuzzer::conv: begin
  auto metadata = Av1MetadataParser::ParseMetadata(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(metadata != nullptr);

  EXPECT_EQ(METADATA_TYPE_TIMECODE, metadata->metadata_type);
  EXPECT_EQ(4, metadata->counting_type);
  EXPECT_EQ(0, metadata->full_timestamp_flag);
  EXPECT_EQ(1, metadata->discontinuity_flag);
  EXPECT_EQ(1, metadata->cnt_dropped_flag);
  EXPECT_EQ(300, metadata->n_frames);
  EXPECT_EQ(1, metadata->seconds_flag);
  EXPECT_EQ(59, metadata->seconds_value);
  EXPECT_EQ(1, metadata->minutes_flag);
  EXPECT_EQ(0, metadata->minutes_value);
  EXPECT_EQ(0, metadata->hours_flag);
  EXPECT_EQ(10, metadata->time_offset_length);
  EXPECT_EQ(513, metadata->time_offset_value);
}

TEST_F(Av1MetadataParserTest, TestTimecodeInvalid) {
  // the full timestamp, with seconds_value = 60
  const uint8_t buffer[] = {0x05, 0x04, 0x03, 0xf8, 0x28, 0x41};
  EXPECT_TRUE(Av1MetadataParser::ParseMetadata(buffer, arraysize(buffer)) ==
              nullptr);
}

TEST_F(Av1MetadataParserTest, TestSampleUnregistered) {
  // metadata_obu (type 6: unregistered user private, ignored)
  const uint8_t buffer[] = {0x06, 0x01, 0x02, 0x03};
  auto metadata = Av1MetadataParser::ParseMetadata(buffer, arraysize(buffer));
  EXPECT_TRUE(metadata != nullptr);
  EXPECT_EQ(6, metadata->metadata_type);
}

TEST_F(Av1MetadataParserTest, TestTruncated) {
  const uint8_t buffer[] = {0x02, 0xae, 0x14, 0x51};
  EXPECT_TRUE(Av1MetadataParser::ParseMetadata(buffer, arraysize(buffer)) ==
              nullptr);
}

}  // namespace av1obu
