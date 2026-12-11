/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_ivf_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1IvfParserTest : public ::testing::Test {
 public:
  Av1IvfParserTest() {}
  ~Av1IvfParserTest() override {}
};

TEST_F(Av1IvfParserTest, TestSampleIvf) {
  // IVF file: 176x144, 1/30 timebase, 2 frames (temporal delimiters)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x44, 0x4b, 0x49, 0x46, 0x00, 0x00, 0x20, 0x00,
      0x41, 0x56, 0x30, 0x31, 0xb0, 0x00, 0x90, 0x00,
      0x1e, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
      0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x12, 0x00, 0x02, 0x00,
      0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x12, 0x00
      // clang-format on
  };

  // fuzzer::conv: begin
  auto ivf = Av1IvfParser::ParseIvf(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(ivf != nullptr);

  EXPECT_EQ("DKIF", ivf->signature);
  EXPECT_EQ(0, ivf->version);
  EXPECT_EQ(32, ivf->header_size);
  EXPECT_EQ("AV01", ivf->fourcc);
  EXPECT_EQ(176, ivf->width);
  EXPECT_EQ(144, ivf->height);
  EXPECT_EQ(30, ivf->timebase_denominator);
  EXPECT_EQ(1, ivf->timebase_numerator);
  EXPECT_EQ(2, ivf->num_frames);
  ASSERT_EQ(2, ivf->frames.size());
  EXPECT_EQ(44, ivf->frames[0].offset);
  EXPECT_EQ(2, ivf->frames[0].frame_size);
  EXPECT_EQ(0, ivf->frames[0].pts);
  EXPECT_EQ(58, ivf->frames[1].offset);
  EXPECT_EQ(2, ivf->frames[1].frame_size);
  EXPECT_EQ(1, ivf->frames[1].pts);
}

TEST_F(Av1IvfParserTest, TestTruncatedFrame) {
  // the second frame claims 16 bytes, but only 2 are there: dropped
  const uint8_t buffer[] = {
      // clang-format off
      0x44, 0x4b, 0x49, 0x46, 0x00, 0x00, 0x20, 0x00,
      0x41, 0x56, 0x30, 0x31, 0xb0, 0x00, 0x90, 0x00,
      0x1e, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
      0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x12, 0x00, 0x10, 0x00,
      0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x12, 0x00
      // clang-format on
  };
  auto ivf = Av1IvfParser::ParseIvf(buffer, arraysize(buffer));
  ASSERT_TRUE(ivf != nullptr);
  EXPECT_EQ(1, ivf->frames.size());
}

TEST_F(Av1IvfParserTest, TestNotIvf) {
  const uint8_t buffer[] = {0x12, 0x00, 0x0a, 0x0e};
  EXPECT_FALSE(Av1IvfParser::IsIvf(buffer, arraysize(buffer)));
  EXPECT_TRUE(Av1IvfParser::ParseIvf(buffer, arraysize(buffer)) == nullptr);
}

}  // namespace av1obu
