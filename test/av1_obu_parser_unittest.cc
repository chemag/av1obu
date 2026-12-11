/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_obu_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1ObuParserTest : public ::testing::Test {
 public:
  Av1ObuParserTest() {}
  ~Av1ObuParserTest() override {}
};

TEST_F(Av1ObuParserTest, TestSampleSequenceHeader) {
  // obu (sequence header: libaom, 176x144, 8-bit 4:2:0, BT.709)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x0a, 0x0e, 0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c,
      0x79, 0xb5, 0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };

  // fuzzer::conv: begin
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto obu = Av1ObuParser::ParseObu(buffer, arraysize(buffer),
                                    &bitstream_parser_state, parsing_options);
  // fuzzer::conv: end

  EXPECT_TRUE(obu != nullptr);

  EXPECT_EQ(OBU_SEQUENCE_HEADER, obu->obu_header->obu_type);
  EXPECT_EQ(1, obu->obu_header->obu_has_size_field);
  EXPECT_EQ(14, obu->obu_size);
  EXPECT_EQ(16, obu->length);
  EXPECT_TRUE(obu->payload_parsed);
  ASSERT_TRUE(obu->sequence_header != nullptr);
  EXPECT_EQ(176, obu->sequence_header->GetMaxFrameWidth());
  // the sequence header goes into the bitstream parser state
  EXPECT_EQ(obu->sequence_header.get(),
            bitstream_parser_state.sequence_header.get());
}

TEST_F(Av1ObuParserTest, TestSampleTemporalDelimiter) {
  // obu (temporal delimiter, followed by another OBU)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x12, 0x00, 0x0a, 0x0e};

  // fuzzer::conv: begin
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto obu = Av1ObuParser::ParseObu(buffer, arraysize(buffer),
                                    &bitstream_parser_state, parsing_options);
  // fuzzer::conv: end

  EXPECT_TRUE(obu != nullptr);

  EXPECT_EQ(OBU_TEMPORAL_DELIMITER, obu->obu_header->obu_type);
  EXPECT_EQ(0, obu->obu_size);
  EXPECT_EQ(2, obu->length);
  EXPECT_TRUE(obu->payload_parsed);
}

TEST_F(Av1ObuParserTest, TestSampleNoSizeField) {
  // obu (metadata HDR CLL, no size field: the OBU fills the buffer)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x28, 0x01, 0x03, 0xe8, 0x01, 0x90, 0x80};

  // fuzzer::conv: begin
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto obu = Av1ObuParser::ParseObu(buffer, arraysize(buffer),
                                    &bitstream_parser_state, parsing_options);
  // fuzzer::conv: end

  EXPECT_TRUE(obu != nullptr);

  EXPECT_EQ(OBU_METADATA, obu->obu_header->obu_type);
  EXPECT_EQ(0, obu->obu_header->obu_has_size_field);
  EXPECT_EQ(6, obu->obu_size);
  EXPECT_EQ(7, obu->length);
  ASSERT_TRUE(obu->metadata != nullptr);
  EXPECT_EQ(1000, obu->metadata->max_cll);
}

TEST_F(Av1ObuParserTest, TestFrameWithoutSequenceHeader) {
  // a frame OBU parses (its header and size), but not its payload
  const uint8_t buffer[] = {0x32, 0x02, 0x14, 0x00};
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto obu = Av1ObuParser::ParseObu(buffer, arraysize(buffer),
                                    &bitstream_parser_state, parsing_options);
  ASSERT_TRUE(obu != nullptr);
  EXPECT_EQ(4, obu->length);
  EXPECT_FALSE(obu->payload_parsed);
  EXPECT_TRUE(obu->frame_header == nullptr);
}

TEST_F(Av1ObuParserTest, TestInvalidSize) {
  // obu_size larger than the buffer
  const uint8_t buffer[] = {0x0a, 0x0e, 0x00, 0x00};
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  EXPECT_TRUE(Av1ObuParser::ParseObu(buffer, arraysize(buffer),
                                     &bitstream_parser_state,
                                     parsing_options) == nullptr);
}

}  // namespace av1obu
