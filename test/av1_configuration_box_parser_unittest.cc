/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_configuration_box_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1ConfigurationBoxParserTest : public ::testing::Test {
 public:
  Av1ConfigurationBoxParserTest() {}
  ~Av1ConfigurationBoxParserTest() override {}
};

TEST_F(Av1ConfigurationBoxParserTest, TestSampleAv1C) {
  // av1C payload (ffmpeg mp4 muxer; libaom, 176x144, 10-bit 4:2:0, PQ)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x81, 0x00, 0x4c, 0x00, 0x0a, 0x0e, 0x00, 0x00,
      0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5, 0xf2, 0xa1,
      0x22, 0x01, 0x20, 0x80
      // clang-format on
  };

  // fuzzer::conv: begin
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto configuration_box = Av1ConfigurationBoxParser::ParseConfigurationBox(
      buffer, arraysize(buffer), &bitstream_parser_state, parsing_options);
  // fuzzer::conv: end

  EXPECT_TRUE(configuration_box != nullptr);

  EXPECT_EQ(1, configuration_box->marker);
  EXPECT_EQ(1, configuration_box->version);
  EXPECT_EQ(0, configuration_box->seq_profile);
  EXPECT_EQ(0, configuration_box->seq_level_idx_0);
  EXPECT_EQ(0, configuration_box->seq_tier_0);
  EXPECT_EQ(1, configuration_box->high_bitdepth);
  EXPECT_EQ(0, configuration_box->twelve_bit);
  EXPECT_EQ(0, configuration_box->monochrome);
  EXPECT_EQ(1, configuration_box->chroma_subsampling_x);
  EXPECT_EQ(1, configuration_box->chroma_subsampling_y);
  EXPECT_EQ(0, configuration_box->chroma_sample_position);
  EXPECT_EQ(0, configuration_box->initial_presentation_delay_present);
  ASSERT_EQ(1, configuration_box->config_obus.size());
  EXPECT_EQ(4, configuration_box->config_obus[0]->offset);
  ASSERT_TRUE(configuration_box->config_obus[0]->sequence_header != nullptr);
  // the configOBUs sequence header goes into the bitstream parser state
  ASSERT_TRUE(bitstream_parser_state.sequence_header != nullptr);
  ASSERT_TRUE(bitstream_parser_state.sequence_header->color_config != nullptr);
  EXPECT_EQ(TC_SMPTE_2084, bitstream_parser_state.sequence_header->color_config
                               ->transfer_characteristics);
}

TEST_F(Av1ConfigurationBoxParserTest, TestSampleNoConfigObus) {
  // av1C payload with no configOBUs
  const uint8_t buffer[] = {0x81, 0x00, 0x0c, 0x00};
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto configuration_box = Av1ConfigurationBoxParser::ParseConfigurationBox(
      buffer, arraysize(buffer), &bitstream_parser_state, parsing_options);
  ASSERT_TRUE(configuration_box != nullptr);
  EXPECT_EQ(0, configuration_box->config_obus.size());
  EXPECT_TRUE(bitstream_parser_state.sequence_header == nullptr);
}

TEST_F(Av1ConfigurationBoxParserTest, TestInvalid) {
  // marker 0
  const uint8_t buffer1[] = {0x01, 0x00, 0x0c, 0x00};
  // version 2
  const uint8_t buffer2[] = {0x82, 0x00, 0x0c, 0x00};
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  EXPECT_TRUE(Av1ConfigurationBoxParser::ParseConfigurationBox(
                  buffer1, arraysize(buffer1), &bitstream_parser_state,
                  parsing_options) == nullptr);
  EXPECT_TRUE(Av1ConfigurationBoxParser::ParseConfigurationBox(
                  buffer2, arraysize(buffer2), &bitstream_parser_state,
                  parsing_options) == nullptr);
}

}  // namespace av1obu
