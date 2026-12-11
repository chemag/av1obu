/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_frame_size_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <vector>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_sequence_header_parser.h"
#include "rtc_common.h"

namespace av1obu {

class Av1FrameSizeParserTest : public ::testing::Test {
 public:
  Av1FrameSizeParserTest() {}
  ~Av1FrameSizeParserTest() override {}
};

TEST_F(Av1FrameSizeParserTest, TestSampleSuperres) {
  // superres_params() and render_size() of a key frame: bits 39-43 of the
  // first frame OBU of media/av1.superres.ivf (re-packed from bit 0 with
  // "ivf_utils.py extract-bits av1.superres.ivf 0 2 39 44")
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xb0};

  // fuzzer::conv: begin
  // sequence_header_obu payload (aomenc --superres-mode=1, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x7b, 0xb5,
      0xf7, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_size = Av1FrameSizeParser::ParseFrameSize(
      buffer, arraysize(buffer), sequence_header.get(),
      /* frame_size_override_flag */ 0);
  // fuzzer::conv: end

  ASSERT_TRUE(sequence_header != nullptr);
  EXPECT_EQ(1, sequence_header->enable_superres);
  ASSERT_TRUE(frame_size != nullptr);

  EXPECT_FALSE(frame_size->with_refs);
  EXPECT_EQ(175, frame_size->frame_width_minus_1);
  EXPECT_EQ(143, frame_size->frame_height_minus_1);
  EXPECT_EQ(1, frame_size->use_superres);
  EXPECT_EQ(3, frame_size->coded_denom);
  EXPECT_EQ(0, frame_size->render_and_frame_size_different);
  // SuperresDenom = coded_denom + SUPERRES_DENOM_MIN
  EXPECT_EQ(12, frame_size->SuperresDenom);
  EXPECT_EQ(176, frame_size->UpscaledWidth);
  // (176 * 8 + 12 / 2) / 12 = 117
  EXPECT_EQ(117, frame_size->FrameWidth);
  EXPECT_EQ(144, frame_size->FrameHeight);
  EXPECT_EQ(30, frame_size->MiCols);
  EXPECT_EQ(36, frame_size->MiRows);
  EXPECT_EQ(176, frame_size->RenderWidth);
  EXPECT_EQ(144, frame_size->RenderHeight);
}

TEST_F(Av1FrameSizeParserTest, TestSampleFrameSizeOverride) {
  // frame_size() and render_size() of an inter frame with
  // frame_size_override_flag set and no found_ref: bits 81-129 of the
  // frame OBU of the second temporal unit of media/av1.resize.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x74, 0x5f, 0x80, 0x57, 0x80, 0x47, 0x80};

  // fuzzer::conv: begin
  // sequence_header_obu payload (aomenc --resize-mode=1, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf3, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_size = Av1FrameSizeParser::ParseFrameSize(
      buffer, arraysize(buffer), sequence_header.get(),
      /* frame_size_override_flag */ 1);
  // fuzzer::conv: end

  ASSERT_TRUE(sequence_header != nullptr);
  ASSERT_TRUE(frame_size != nullptr);

  EXPECT_EQ(116, frame_size->frame_width_minus_1);
  EXPECT_EQ(95, frame_size->frame_height_minus_1);
  EXPECT_EQ(0, frame_size->use_superres);
  EXPECT_EQ(1, frame_size->render_and_frame_size_different);
  EXPECT_EQ(175, frame_size->render_width_minus_1);
  EXPECT_EQ(143, frame_size->render_height_minus_1);
  EXPECT_EQ(117, frame_size->UpscaledWidth);
  EXPECT_EQ(117, frame_size->FrameWidth);
  EXPECT_EQ(96, frame_size->FrameHeight);
  EXPECT_EQ(30, frame_size->MiCols);
  EXPECT_EQ(24, frame_size->MiRows);
  EXPECT_EQ(176, frame_size->RenderWidth);
  EXPECT_EQ(144, frame_size->RenderHeight);
}

TEST_F(Av1FrameSizeParserTest, TestSampleFrameSizeWithRefs) {
  // frame_size_with_refs() of an inter frame that copies the size of the
  // previous frame (found_ref[4] = 1, ref_frame_idx[4] = 1): bits 66-71 of
  // the second frame OBU of the second temporal unit of
  // media/av1.resize.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x08};

  // fuzzer::conv: begin
  // sequence_header_obu payload (aomenc --resize-mode=1, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf3, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  // the previous frame (117x96, rendered at 176x144) went into slot 1
  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.RefValid[0] = 1;
  bitstream_parser_state.RefUpscaledWidth[0] = 176;
  bitstream_parser_state.RefFrameHeight[0] = 144;
  bitstream_parser_state.RefRenderWidth[0] = 176;
  bitstream_parser_state.RefRenderHeight[0] = 144;
  bitstream_parser_state.RefValid[1] = 1;
  bitstream_parser_state.RefUpscaledWidth[1] = 117;
  bitstream_parser_state.RefFrameHeight[1] = 96;
  bitstream_parser_state.RefRenderWidth[1] = 176;
  bitstream_parser_state.RefRenderHeight[1] = 144;
  const std::vector<uint32_t> ref_frame_idx = {0, 0, 0, 0, 1, 0, 0};
  auto frame_size = Av1FrameSizeParser::ParseFrameSizeWithRefs(
      buffer, arraysize(buffer), sequence_header.get(),
      /* frame_size_override_flag */ 1, ref_frame_idx, &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(sequence_header != nullptr);
  ASSERT_TRUE(frame_size != nullptr);

  EXPECT_TRUE(frame_size->with_refs);
  EXPECT_THAT(frame_size->found_ref,
              ::testing::ElementsAreArray({0, 0, 0, 0, 1}));
  EXPECT_TRUE(frame_size->IsFoundRef());
  EXPECT_EQ(117, frame_size->UpscaledWidth);
  EXPECT_EQ(117, frame_size->FrameWidth);
  EXPECT_EQ(96, frame_size->FrameHeight);
  EXPECT_EQ(30, frame_size->MiCols);
  EXPECT_EQ(24, frame_size->MiRows);
  EXPECT_EQ(176, frame_size->RenderWidth);
  EXPECT_EQ(144, frame_size->RenderHeight);
}

TEST_F(Av1FrameSizeParserTest, TestFrameSizeWithInvalidRef) {
  // found_ref[0] = 1, but no valid reference frame
  const uint8_t buffer[] = {0x80};
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf3, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  ASSERT_TRUE(sequence_header != nullptr);
  Av1BitstreamParserState bitstream_parser_state;
  const std::vector<uint32_t> ref_frame_idx = {0, 0, 0, 0, 0, 0, 0};
  EXPECT_TRUE(Av1FrameSizeParser::ParseFrameSizeWithRefs(
                  buffer, arraysize(buffer), sequence_header.get(), 1,
                  ref_frame_idx, &bitstream_parser_state) == nullptr);
}

TEST_F(Av1FrameSizeParserTest, TestFrameSizeTooLarge) {
  // frame_width_minus_1 = 255 > max_frame_width_minus_1 = 175
  const uint8_t buffer[] = {0xff, 0x5f, 0x00};
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf3, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  ASSERT_TRUE(sequence_header != nullptr);
  EXPECT_TRUE(Av1FrameSizeParser::ParseFrameSize(buffer, arraysize(buffer),
                                                 sequence_header.get(),
                                                 1) == nullptr);
}

}  // namespace av1obu
