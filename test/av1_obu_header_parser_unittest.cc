/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_obu_header_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1ObuHeaderParserTest : public ::testing::Test {
 public:
  Av1ObuHeaderParserTest() {}
  ~Av1ObuHeaderParserTest() override {}
};

TEST_F(Av1ObuHeaderParserTest, TestSampleSequenceHeader) {
  // obu_header (sequence header, with size field)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x0a};

  // fuzzer::conv: begin
  auto obu_header =
      Av1ObuHeaderParser::ParseObuHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(obu_header != nullptr);

  EXPECT_EQ(0, obu_header->obu_forbidden_bit);
  EXPECT_EQ(OBU_SEQUENCE_HEADER, obu_header->obu_type);
  EXPECT_EQ(0, obu_header->obu_extension_flag);
  EXPECT_EQ(1, obu_header->obu_has_size_field);
  EXPECT_EQ(0, obu_header->obu_reserved_1bit);
}

TEST_F(Av1ObuHeaderParserTest, TestSampleFrameWithExtension) {
  // obu_header (frame, with extension: temporal_id 2, spatial_id 1)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x36, 0x48};

  // fuzzer::conv: begin
  auto obu_header =
      Av1ObuHeaderParser::ParseObuHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(obu_header != nullptr);

  EXPECT_EQ(OBU_FRAME, obu_header->obu_type);
  EXPECT_EQ(1, obu_header->obu_extension_flag);
  EXPECT_EQ(1, obu_header->obu_has_size_field);
  EXPECT_EQ(2, obu_header->temporal_id);
  EXPECT_EQ(1, obu_header->spatial_id);
  EXPECT_EQ(0, obu_header->extension_header_reserved_3bits);
}

TEST_F(Av1ObuHeaderParserTest, TestGetObuType) {
  const uint8_t buffer[] = {0x12, 0x00};
  uint32_t obu_type = 0;
  EXPECT_TRUE(
      Av1ObuHeaderParser::GetObuType(buffer, arraysize(buffer), obu_type));
  EXPECT_EQ(OBU_TEMPORAL_DELIMITER, obu_type);
}

TEST_F(Av1ObuHeaderParserTest, TestInvalid) {
  // obu_forbidden_bit set
  const uint8_t buffer1[] = {0x8a};
  EXPECT_TRUE(Av1ObuHeaderParser::ParseObuHeader(buffer1, arraysize(buffer1)) ==
              nullptr);
  // extension flag set, but no extension byte
  const uint8_t buffer2[] = {0x36};
  EXPECT_TRUE(Av1ObuHeaderParser::ParseObuHeader(buffer2, arraysize(buffer2)) ==
              nullptr);
}

}  // namespace av1obu
