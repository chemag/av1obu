/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_bitstream_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1BitstreamParserTest : public ::testing::Test {
 public:
  Av1BitstreamParserTest() {}
  ~Av1BitstreamParserTest() override {}
};

TEST_F(Av1BitstreamParserTest, TestSampleTemporalUnit) {
  // low-overhead bitstream: temporal delimiter, sequence header, and a
  // (hidden inter) frame OBU (libaom, 176x144, 8-bit 4:2:0, BT.709)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x12, 0x00, 0x0a, 0x0e, 0x00, 0x00, 0x00, 0x03,
      0xbd, 0x7c, 0x79, 0xb5, 0xf2, 0x20, 0x20, 0x20,
      0x20, 0x80, 0x32, 0x14, 0x29, 0x01, 0x70, 0x40,
      0x00, 0x10, 0x01, 0xa4, 0xe8, 0x06, 0x9a, 0x78,
      0x62, 0x80, 0x00, 0x70, 0x00, 0x9c, 0xe9, 0x5f
      // clang-format on
  };

  // fuzzer::conv: begin
  ParsingOptions parsing_options;
  auto bitstream = Av1BitstreamParser::ParseBitstream(buffer, arraysize(buffer),
                                                      parsing_options);
  // fuzzer::conv: end

  EXPECT_TRUE(bitstream != nullptr);

  ASSERT_EQ(3, bitstream->obus.size());
  EXPECT_EQ(0, bitstream->unparsed_length);

  EXPECT_EQ(OBU_TEMPORAL_DELIMITER, bitstream->obus[0]->obu_header->obu_type);
  EXPECT_EQ(0, bitstream->obus[0]->offset);
  EXPECT_EQ(2, bitstream->obus[0]->length);

  EXPECT_EQ(OBU_SEQUENCE_HEADER, bitstream->obus[1]->obu_header->obu_type);
  EXPECT_EQ(2, bitstream->obus[1]->offset);
  EXPECT_EQ(16, bitstream->obus[1]->length);
  ASSERT_TRUE(bitstream->obus[1]->sequence_header != nullptr);
  ASSERT_TRUE(bitstream->obus[1]->sequence_header->color_config != nullptr);
  EXPECT_EQ(CP_BT_709,
            bitstream->obus[1]->sequence_header->color_config->color_primaries);

  EXPECT_EQ(OBU_FRAME, bitstream->obus[2]->obu_header->obu_type);
  EXPECT_EQ(18, bitstream->obus[2]->offset);
  EXPECT_EQ(22, bitstream->obus[2]->length);
  // the frame header uses the sequence header seen before it
  ASSERT_TRUE(bitstream->obus[2]->frame_header != nullptr);
  EXPECT_EQ(INTER_FRAME, bitstream->obus[2]->frame_header->frame_type);
  EXPECT_EQ(0, bitstream->obus[2]->frame_header->show_frame);
  EXPECT_EQ(2, bitstream->obus[2]->frame_header->order_hint);
}

TEST_F(Av1BitstreamParserTest, TestSampleIvf) {
  // IVF file with one frame: a temporal delimiter and a sequence header
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x44, 0x4b, 0x49, 0x46, 0x00, 0x00, 0x20, 0x00,
      0x41, 0x56, 0x30, 0x31, 0xb0, 0x00, 0x90, 0x00,
      0x1e, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
      0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x12, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x12, 0x00, 0x0a, 0x0e,
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };

  // fuzzer::conv: begin
  ParsingOptions parsing_options;
  auto ivf_bitstream = Av1BitstreamParser::ParseIvfBitstream(
      buffer, arraysize(buffer), parsing_options);
  // fuzzer::conv: end

  EXPECT_TRUE(ivf_bitstream != nullptr);

  ASSERT_TRUE(ivf_bitstream->ivf != nullptr);
  EXPECT_EQ("AV01", ivf_bitstream->ivf->fourcc);
  ASSERT_EQ(1, ivf_bitstream->frames.size());
  ASSERT_EQ(2, ivf_bitstream->frames[0]->obus.size());
  // OBU offsets are file offsets
  EXPECT_EQ(44, ivf_bitstream->frames[0]->obus[0]->offset);
  EXPECT_EQ(46, ivf_bitstream->frames[0]->obus[1]->offset);
  EXPECT_TRUE(ivf_bitstream->frames[0]->obus[1]->sequence_header != nullptr);
}

TEST_F(Av1BitstreamParserTest, TestTrailingGarbage) {
  // a temporal delimiter, then an OBU whose size runs past the buffer
  const uint8_t buffer[] = {0x12, 0x00, 0x0a, 0x0e, 0x00};
  ParsingOptions parsing_options;
  auto bitstream = Av1BitstreamParser::ParseBitstream(buffer, arraysize(buffer),
                                                      parsing_options);
  ASSERT_TRUE(bitstream != nullptr);
  EXPECT_EQ(1, bitstream->obus.size());
  EXPECT_EQ(3, bitstream->unparsed_length);
}

}  // namespace av1obu
