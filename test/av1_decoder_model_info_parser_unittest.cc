/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_decoder_model_info_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1DecoderModelInfoParserTest : public ::testing::Test {
 public:
  Av1DecoderModelInfoParserTest() {}
  ~Av1DecoderModelInfoParserTest() override {}
};

TEST_F(Av1DecoderModelInfoParserTest, TestSampleDecoderModelInfo) {
  // decoder_model_info (from "aomenc --timing-info=model")
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x78, 0x00, 0x00, 0x00, 0x0a, 0x52};

  // fuzzer::conv: begin
  auto decoder_model_info = Av1DecoderModelInfoParser::ParseDecoderModelInfo(
      buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(decoder_model_info != nullptr);

  EXPECT_EQ(15, decoder_model_info->buffer_delay_length_minus_1);
  EXPECT_EQ(1, decoder_model_info->num_units_in_decoding_tick);
  EXPECT_EQ(9, decoder_model_info->buffer_removal_time_length_minus_1);
  EXPECT_EQ(9, decoder_model_info->frame_presentation_time_length_minus_1);
}

TEST_F(Av1DecoderModelInfoParserTest, TestTruncated) {
  const uint8_t buffer[] = {0x78, 0x00, 0x00, 0x00, 0x0a};
  EXPECT_TRUE(Av1DecoderModelInfoParser::ParseDecoderModelInfo(
                  buffer, arraysize(buffer)) == nullptr);
}

}  // namespace av1obu
