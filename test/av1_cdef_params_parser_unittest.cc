/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_cdef_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1CdefParamsParserTest : public ::testing::Test {
 public:
  Av1CdefParamsParserTest() {}
  ~Av1CdefParamsParserTest() override {}
};

TEST_F(Av1CdefParamsParserTest, TestSampleKeyFrame) {
  // cdef_params() of a 4:2:0 key frame: bits 91-106 of the first frame OBU
  // of media/av1.420.8bit.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x4b, 0x82, 0x80};

  // fuzzer::conv: begin
  auto cdef_params = Av1CdefParamsParser::ParseCdefParams(
      buffer, arraysize(buffer), /* NumPlanes */ 3, /* CodedLossless */ 0,
      /* allow_intrabc */ 0, /* enable_cdef */ 1);
  // fuzzer::conv: end

  ASSERT_TRUE(cdef_params != nullptr);

  EXPECT_TRUE(cdef_params->IsCoded());
  EXPECT_EQ(1, cdef_params->cdef_damping_minus_3);
  EXPECT_EQ(4, cdef_params->CdefDamping);
  EXPECT_EQ(0, cdef_params->cdef_bits);
  EXPECT_THAT(cdef_params->cdef_y_pri_strength,
              ::testing::ElementsAreArray({11}));
  EXPECT_THAT(cdef_params->cdef_y_sec_strength,
              ::testing::ElementsAreArray({2}));
  EXPECT_THAT(cdef_params->cdef_uv_pri_strength,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(cdef_params->cdef_uv_sec_strength,
              ::testing::ElementsAreArray({2}));
}

TEST_F(Av1CdefParamsParserTest, TestSampleMonochrome) {
  // cdef_params() of a monochrome key frame with 2 strengths (cdef_bits =
  // 1): bits 77-94 of the first frame OBU of media/av1.mono.8bit.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x5b, 0x82, 0x00};

  // fuzzer::conv: begin
  auto cdef_params = Av1CdefParamsParser::ParseCdefParams(
      buffer, arraysize(buffer), /* NumPlanes */ 1, /* CodedLossless */ 0,
      /* allow_intrabc */ 0, /* enable_cdef */ 1);
  // fuzzer::conv: end

  ASSERT_TRUE(cdef_params != nullptr);

  EXPECT_EQ(1, cdef_params->cdef_bits);
  EXPECT_THAT(cdef_params->cdef_y_pri_strength,
              ::testing::ElementsAreArray({11, 0}));
  EXPECT_THAT(cdef_params->cdef_y_sec_strength,
              ::testing::ElementsAreArray({2, 2}));
  EXPECT_TRUE(cdef_params->cdef_uv_pri_strength.empty());
  EXPECT_TRUE(cdef_params->cdef_uv_sec_strength.empty());
}

TEST_F(Av1CdefParamsParserTest, TestSampleSecStrength3) {
  // cdef_params() of an inter frame with a coded secondary strength of 3
  // (which means 4): bits 119-134 of the frame OBU of the second temporal
  // unit of media/av1.screen.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x80, 0xf5};

  // fuzzer::conv: begin
  auto cdef_params = Av1CdefParamsParser::ParseCdefParams(
      buffer, arraysize(buffer), /* NumPlanes */ 3, /* CodedLossless */ 0,
      /* allow_intrabc */ 0, /* enable_cdef */ 1);
  // fuzzer::conv: end

  ASSERT_TRUE(cdef_params != nullptr);

  EXPECT_EQ(2, cdef_params->cdef_damping_minus_3);
  EXPECT_EQ(0, cdef_params->cdef_bits);
  EXPECT_THAT(cdef_params->cdef_y_pri_strength,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(cdef_params->cdef_y_sec_strength,
              ::testing::ElementsAreArray({3}));
  EXPECT_EQ(4, cdef_params->GetCdefYSecStrength(0));
  EXPECT_THAT(cdef_params->cdef_uv_pri_strength,
              ::testing::ElementsAreArray({13}));
  EXPECT_THAT(cdef_params->cdef_uv_sec_strength,
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(1, cdef_params->GetCdefUvSecStrength(0));
}

TEST_F(Av1CdefParamsParserTest, TestNotCoded) {
  // allow_intrabc (or CodedLossless, or !enable_cdef): nothing is read
  const uint8_t buffer[] = {0xff};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto cdef_params =
      Av1CdefParamsParser::ParseCdefParams(&bit_buffer, 3, 0, 1, 1);
  ASSERT_TRUE(cdef_params != nullptr);
  EXPECT_FALSE(cdef_params->IsCoded());
  EXPECT_EQ(8, bit_buffer.RemainingBitCount());
  EXPECT_EQ(0, cdef_params->cdef_bits);
  EXPECT_EQ(3, cdef_params->CdefDamping);
  EXPECT_EQ(0, cdef_params->GetCdefYSecStrength(0));
}

}  // namespace av1obu
