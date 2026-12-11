/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_obu_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_frame_header_parser.h"
#include "av1_sequence_header_parser.h"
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

TEST_F(Av1ObuParserTest, TestSampleRedundantFrameHeader) {
  // an OBU_REDUNDANT_FRAME_HEADER (frame_header_copy()) of the frame
  // header OBU of the second temporal unit of media/av1.tiles.er.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x3a, 0x27, 0x25, 0x10, 0x11, 0x04, 0x02, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0xa3, 0x8a,
      0x01, 0xb6, 0xc6, 0x5c, 0x51, 0x75, 0x80, 0x40,
      0x10
      // clang-format on
  };

  // fuzzer::conv: begin
  // sequence_header_obu payload (aomenc --error-resilient=1, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x7f, 0x03,
      0x6b, 0xe6, 0x01
      // clang-format on
  };
  // the uncompressed_header() of the key frame (first temporal unit)
  const uint8_t key_frame_buffer[] = {
      // clang-format off
      0x14, 0x40, 0x40, 0x00, 0x68, 0xda, 0x81, 0x85,
      0x96, 0x52, 0x62, 0x5b, 0x82, 0x0a, 0xc0, 0x28
      // clang-format on
  };
  // the frame header OBU (OBU_FRAME_HEADER) that the copy repeats
  const uint8_t frame_header_buffer[] = {
      // clang-format off
      0x1a, 0x27, 0x25, 0x10, 0x11, 0x04, 0x02, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0xa3, 0x8a,
      0x01, 0xb6, 0xc6, 0x5c, 0x51, 0x75, 0x80, 0x40,
      0x10
      // clang-format on
  };
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  bitstream_parser_state.sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(
          sequence_header_buffer, sizeof(sequence_header_buffer));
  auto key_frame = Av1FrameHeaderParser::ParseFrameHeader(
      key_frame_buffer, sizeof(key_frame_buffer), &bitstream_parser_state, 0,
      0);
  auto frame_header_obu =
      Av1ObuParser::ParseObu(frame_header_buffer, sizeof(frame_header_buffer),
                             &bitstream_parser_state, parsing_options);
  auto obu = Av1ObuParser::ParseObu(buffer, arraysize(buffer),
                                    &bitstream_parser_state, parsing_options);
  // fuzzer::conv: end

  ASSERT_TRUE(bitstream_parser_state.sequence_header != nullptr);
  ASSERT_TRUE(key_frame != nullptr);
  ASSERT_TRUE(frame_header_obu != nullptr);
  ASSERT_TRUE(frame_header_obu->frame_header != nullptr);
  EXPECT_FALSE(frame_header_obu->frame_header_copy);
  EXPECT_EQ(4113, frame_header_obu->frame_header->current_frame_id);

  ASSERT_TRUE(obu != nullptr);
  EXPECT_EQ(OBU_REDUNDANT_FRAME_HEADER, obu->obu_header->obu_type);
  EXPECT_TRUE(obu->payload_parsed);
  // the copy shares the frame header it repeats
  EXPECT_TRUE(obu->frame_header_copy);
  EXPECT_EQ(frame_header_obu->frame_header.get(), obu->frame_header.get());
  // 307 bits, then the trailing bits
  EXPECT_EQ(39, obu->parsed_length);
  EXPECT_EQ(1, bitstream_parser_state.SeenFrameHeader);
  // no tile group parsed yet: the frame is still in its first tile
  EXPECT_EQ(0, bitstream_parser_state.TileNum);
}

TEST_F(Av1ObuParserTest, TestRedundantFrameHeaderMismatch) {
  // a frame header copy that differs from the frame header
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x7f, 0x03,
      0x6b, 0xe6, 0x01
      // clang-format on
  };
  const uint8_t key_frame_buffer[] = {
      // clang-format off
      0x14, 0x40, 0x40, 0x00, 0x68, 0xda, 0x81, 0x85,
      0x96, 0x52, 0x62, 0x5b, 0x82, 0x0a, 0xc0, 0x28
      // clang-format on
  };
  uint8_t frame_header_buffer[] = {
      // clang-format off
      0x1a, 0x27, 0x25, 0x10, 0x11, 0x04, 0x02, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0xa3, 0x8a,
      0x01, 0xb6, 0xc6, 0x5c, 0x51, 0x75, 0x80, 0x40,
      0x10
      // clang-format on
  };
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  bitstream_parser_state.sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(
          sequence_header_buffer, sizeof(sequence_header_buffer));
  ASSERT_TRUE(Av1FrameHeaderParser::ParseFrameHeader(
                  key_frame_buffer, sizeof(key_frame_buffer),
                  &bitstream_parser_state, 0, 0) != nullptr);
  ASSERT_TRUE(Av1ObuParser::ParseObu(
                  frame_header_buffer, sizeof(frame_header_buffer),
                  &bitstream_parser_state, parsing_options) != nullptr);
  // OBU_REDUNDANT_FRAME_HEADER, with one bit flipped
  frame_header_buffer[0] = 0x3a;
  frame_header_buffer[30] ^= 0x01;
  auto obu =
      Av1ObuParser::ParseObu(frame_header_buffer, sizeof(frame_header_buffer),
                             &bitstream_parser_state, parsing_options);
  ASSERT_TRUE(obu != nullptr);
  EXPECT_FALSE(obu->payload_parsed);
  EXPECT_FALSE(obu->frame_header_copy);
}

}  // namespace av1obu
