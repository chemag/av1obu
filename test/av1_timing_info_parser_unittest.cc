/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_timing_info_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1TimingInfoParserTest : public ::testing::Test {
 public:
  Av1TimingInfoParserTest() {}
  ~Av1TimingInfoParserTest() override {}
};

TEST_F(Av1TimingInfoParserTest, TestSampleVariableInterval) {
  // timing_info (from "aomenc --timing-info=model")
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x1e,
      0x00
      // clang-format on
  };

  // fuzzer::conv: begin
  auto timing_info =
      Av1TimingInfoParser::ParseTimingInfo(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(timing_info != nullptr);

  EXPECT_EQ(1, timing_info->num_units_in_display_tick);
  EXPECT_EQ(30, timing_info->time_scale);
  EXPECT_EQ(0, timing_info->equal_picture_interval);
}

TEST_F(Av1TimingInfoParserTest, TestSampleEqualInterval) {
  // timing_info (29.97 fps, equal_picture_interval, num_ticks... = 3)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x03, 0xe9, 0x00, 0x00, 0x75, 0x30,
      0x90
      // clang-format on
  };

  // fuzzer::conv: begin
  auto timing_info =
      Av1TimingInfoParser::ParseTimingInfo(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(timing_info != nullptr);

  EXPECT_EQ(1001, timing_info->num_units_in_display_tick);
  EXPECT_EQ(30000, timing_info->time_scale);
  EXPECT_EQ(1, timing_info->equal_picture_interval);
  EXPECT_EQ(3, timing_info->num_ticks_per_picture_minus_1);
}

TEST_F(Av1TimingInfoParserTest, TestInvalid) {
  // time_scale == 0
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
      0x00
      // clang-format on
  };
  EXPECT_TRUE(Av1TimingInfoParser::ParseTimingInfo(buffer, arraysize(buffer)) ==
              nullptr);
}

}  // namespace av1obu
