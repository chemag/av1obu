/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_color_config_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1ColorConfigParserTest : public ::testing::Test {
 public:
  Av1ColorConfigParserTest() {}
  ~Av1ColorConfigParserTest() override {}
};

TEST_F(Av1ColorConfigParserTest, TestSampleProfile0Bt709) {
  // color_config (profile 0, 8-bit 4:2:0, BT.709, chroma_sample_position 1)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x20, 0x20, 0x20, 0x24};

  // fuzzer::conv: begin
  auto color_config =
      Av1ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 0);
  // fuzzer::conv: end

  EXPECT_TRUE(color_config != nullptr);

  EXPECT_EQ(0, color_config->high_bitdepth);
  EXPECT_EQ(0, color_config->mono_chrome);
  EXPECT_EQ(1, color_config->color_description_present_flag);
  EXPECT_EQ(CP_BT_709, color_config->color_primaries);
  EXPECT_EQ(TC_BT_709, color_config->transfer_characteristics);
  EXPECT_EQ(MC_BT_709, color_config->matrix_coefficients);
  EXPECT_EQ(0, color_config->color_range);
  EXPECT_EQ(1, color_config->subsampling_x);
  EXPECT_EQ(1, color_config->subsampling_y);
  EXPECT_EQ(CSP_VERTICAL, color_config->chroma_sample_position);
  EXPECT_EQ(0, color_config->separate_uv_delta_q);
  EXPECT_EQ(8, color_config->BitDepth);
  EXPECT_EQ(3, color_config->NumPlanes);
  EXPECT_EQ(1, color_config->GetChromaFormatIdc());
}

TEST_F(Av1ColorConfigParserTest, TestSampleProfile1Srgb) {
  // color_config (profile 1, 8-bit sRGB: color_range is implicit)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x40, 0x43, 0x40, 0x00};

  // fuzzer::conv: begin
  auto color_config =
      Av1ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 1);
  // fuzzer::conv: end

  EXPECT_TRUE(color_config != nullptr);

  EXPECT_EQ(CP_BT_709, color_config->color_primaries);
  EXPECT_EQ(TC_SRGB, color_config->transfer_characteristics);
  EXPECT_EQ(MC_IDENTITY, color_config->matrix_coefficients);
  EXPECT_EQ(1, color_config->color_range);
  EXPECT_EQ(0, color_config->subsampling_x);
  EXPECT_EQ(0, color_config->subsampling_y);
  EXPECT_EQ(3, color_config->GetChromaFormatIdc());
}

TEST_F(Av1ColorConfigParserTest, TestSampleProfile2TwelveBit422) {
  // color_config (profile 2, 12-bit 4:2:2, full range)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xcd};

  // fuzzer::conv: begin
  auto color_config =
      Av1ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 2);
  // fuzzer::conv: end

  EXPECT_TRUE(color_config != nullptr);

  EXPECT_EQ(1, color_config->high_bitdepth);
  EXPECT_EQ(1, color_config->twelve_bit);
  EXPECT_EQ(12, color_config->BitDepth);
  EXPECT_EQ(0, color_config->color_description_present_flag);
  EXPECT_EQ(CP_UNSPECIFIED, color_config->color_primaries);
  EXPECT_EQ(1, color_config->color_range);
  EXPECT_EQ(1, color_config->subsampling_x);
  EXPECT_EQ(0, color_config->subsampling_y);
  EXPECT_EQ(1, color_config->separate_uv_delta_q);
  EXPECT_EQ(2, color_config->GetChromaFormatIdc());
}

TEST_F(Av1ColorConfigParserTest, TestSampleProfile2TenBit) {
  // color_config (profile 2, 10-bit: always 4:2:2)
  const uint8_t buffer[] = {0x80};
  auto color_config =
      Av1ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 2);
  EXPECT_TRUE(color_config != nullptr);
  EXPECT_EQ(10, color_config->BitDepth);
  EXPECT_EQ(1, color_config->subsampling_x);
  EXPECT_EQ(0, color_config->subsampling_y);
}

TEST_F(Av1ColorConfigParserTest, TestInvalidProfile) {
  const uint8_t buffer[] = {0x00, 0x00};
  EXPECT_TRUE(Av1ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer),
                                                     3) == nullptr);
}

}  // namespace av1obu
