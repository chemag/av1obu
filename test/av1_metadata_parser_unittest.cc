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
