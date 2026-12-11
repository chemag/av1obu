/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_frame_header_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "av1_sequence_header_parser.h"
#include "rtc_common.h"

namespace av1obu {

class Av1FrameHeaderParserTest : public ::testing::Test {
 public:
  Av1FrameHeaderParserTest() {}
  ~Av1FrameHeaderParserTest() override {}
};

TEST_F(Av1FrameHeaderParserTest, TestSampleKeyFrame) {
  // frame_obu payload start (shown key frame)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x14, 0x00, 0x23, 0x48, 0x30, 0x92, 0x47, 0x2c
      // clang-format on
  };

  // fuzzer::conv: begin
  // sequence_header_obu payload (libaom, 176x144, 8-bit 4:2:0, BT.709)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      buffer, arraysize(buffer), sequence_header.get());
  // fuzzer::conv: end

  ASSERT_TRUE(sequence_header != nullptr);
  EXPECT_TRUE(frame_header != nullptr);

  EXPECT_EQ(0, frame_header->show_existing_frame);
  EXPECT_EQ(KEY_FRAME, frame_header->frame_type);
  EXPECT_EQ(1, frame_header->FrameIsIntra);
  EXPECT_EQ(1, frame_header->show_frame);
  EXPECT_EQ(0, frame_header->showable_frame);
  EXPECT_EQ(1, frame_header->error_resilient_mode);
  EXPECT_EQ(0, frame_header->disable_cdf_update);
  EXPECT_EQ(1, frame_header->allow_screen_content_tools);
  EXPECT_EQ(1, frame_header->force_integer_mv);
  EXPECT_EQ(0, frame_header->frame_size_override_flag);
  EXPECT_EQ(0, frame_header->order_hint);
  EXPECT_EQ(kPrimaryRefNone, frame_header->primary_ref_frame);
}

TEST_F(Av1FrameHeaderParserTest, TestSampleHiddenInterFrame) {
  // frame_obu payload start (hidden inter frame: an alt-ref)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x29, 0x01, 0x70, 0x40, 0x00, 0x10, 0x01, 0xa4
      // clang-format on
  };

  // fuzzer::conv: begin
  // sequence_header_obu payload (libaom, 176x144, 8-bit 4:2:0, BT.709)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      buffer, arraysize(buffer), sequence_header.get());
  // fuzzer::conv: end

  ASSERT_TRUE(sequence_header != nullptr);
  EXPECT_TRUE(frame_header != nullptr);

  EXPECT_EQ(INTER_FRAME, frame_header->frame_type);
  EXPECT_EQ(0, frame_header->FrameIsIntra);
  EXPECT_EQ(0, frame_header->show_frame);
  EXPECT_EQ(1, frame_header->showable_frame);
  EXPECT_EQ(0, frame_header->error_resilient_mode);
  EXPECT_EQ(1, frame_header->allow_screen_content_tools);
  EXPECT_EQ(0, frame_header->force_integer_mv);
  EXPECT_EQ(2, frame_header->order_hint);
  EXPECT_EQ(7, frame_header->primary_ref_frame);
}

TEST_F(Av1FrameHeaderParserTest, TestSampleShowExistingFrame) {
  // frame_header_obu payload (show_existing_frame)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xa8};

  // fuzzer::conv: begin
  // sequence_header_obu payload (libaom, 176x144, 8-bit 4:2:0, BT.709)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      buffer, arraysize(buffer), sequence_header.get());
  // fuzzer::conv: end

  ASSERT_TRUE(sequence_header != nullptr);
  EXPECT_TRUE(frame_header != nullptr);

  EXPECT_EQ(1, frame_header->show_existing_frame);
  EXPECT_EQ(2, frame_header->frame_to_show_map_idx);
  EXPECT_FALSE(frame_header->IsFrameTypeKnown());
}

TEST_F(Av1FrameHeaderParserTest, TestSampleTemporalPointInfo) {
  // frame_obu payload start (shown inter frame, with temporal_point_info)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x30, 0x04, 0x80, 0x7c, 0x01, 0x02, 0x00, 0x00
      // clang-format on
  };

  // fuzzer::conv: begin
  // sequence_header_obu payload (aomenc --timing-info=model, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
      0x79, 0x78, 0x00, 0x00, 0x00, 0x0a, 0x53, 0x00,
      0x00, 0x03, 0x5f, 0x91, 0x5f, 0x90, 0xbb, 0xbd,
      0x7c, 0x79, 0xb5, 0xf3, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      buffer, arraysize(buffer), sequence_header.get());
  // fuzzer::conv: end

  ASSERT_TRUE(sequence_header != nullptr);
  EXPECT_TRUE(frame_header != nullptr);

  EXPECT_EQ(INTER_FRAME, frame_header->frame_type);
  EXPECT_EQ(1, frame_header->show_frame);
  EXPECT_EQ(1, frame_header->frame_presentation_time);
  EXPECT_EQ(1, frame_header->showable_frame);
  EXPECT_EQ(0, frame_header->error_resilient_mode);
  EXPECT_EQ(1, frame_header->order_hint);
  EXPECT_EQ(7, frame_header->primary_ref_frame);
}

TEST_F(Av1FrameHeaderParserTest, TestNoSequenceHeader) {
  const uint8_t buffer[] = {0x14, 0x00, 0x23, 0x48};
  EXPECT_TRUE(Av1FrameHeaderParser::ParseFrameHeader(buffer, arraysize(buffer),
                                                     nullptr) == nullptr);
}

}  // namespace av1obu
