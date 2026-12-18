/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_frame_header_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>

#include "av1_bitstream_parser_state.h"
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
  // frame_obu payload: uncompressed_header() of a shown key frame (the
  // first frame of media/av1.420.8bit.bt709.ivf)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x14, 0x00, 0x23, 0x48, 0x30, 0x92, 0x47, 0x2c,
      0x4b, 0x75, 0xc1, 0x05, 0x00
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
  ASSERT_TRUE(frame_header != nullptr);

  EXPECT_EQ(0, frame_header->show_existing_frame);
  EXPECT_EQ(KEY_FRAME, frame_header->frame_type);
  EXPECT_EQ(1, frame_header->FrameIsIntra);
  EXPECT_EQ(1, frame_header->show_frame);
  EXPECT_EQ(0, frame_header->showable_frame);
  EXPECT_EQ(1, frame_header->error_resilient_mode);
  EXPECT_EQ(0, frame_header->disable_cdf_update);
  EXPECT_EQ(1, frame_header->allow_screen_content_tools);
  // coded 0, then set to 1 for an intra frame
  EXPECT_EQ(0, frame_header->force_integer_mv_coded);
  EXPECT_EQ(1, frame_header->force_integer_mv);
  EXPECT_EQ(0, frame_header->frame_size_override_flag);
  EXPECT_EQ(0, frame_header->order_hint);
  EXPECT_EQ(kPrimaryRefNone, frame_header->primary_ref_frame);
  EXPECT_EQ(0xff, frame_header->refresh_frame_flags);
  // frame_size(), render_size()
  ASSERT_TRUE(frame_header->frame_size != nullptr);
  EXPECT_EQ(176, frame_header->FrameWidth);
  EXPECT_EQ(144, frame_header->FrameHeight);
  EXPECT_EQ(176, frame_header->RenderWidth);
  EXPECT_EQ(144, frame_header->RenderHeight);
  EXPECT_EQ(44, frame_header->MiCols);
  EXPECT_EQ(36, frame_header->MiRows);
  EXPECT_EQ(0, frame_header->allow_intrabc);
  EXPECT_EQ(0, frame_header->disable_frame_end_update_cdf);
  // tile_info()
  ASSERT_TRUE(frame_header->tile_info != nullptr);
  EXPECT_EQ(1, frame_header->tile_info->TileCols);
  EXPECT_EQ(1, frame_header->tile_info->TileRows);
  // quantization_params()
  ASSERT_TRUE(frame_header->quantization_params != nullptr);
  EXPECT_EQ(105, frame_header->quantization_params->base_q_idx);
  ASSERT_TRUE(frame_header->segmentation_params != nullptr);
  EXPECT_EQ(0, frame_header->segmentation_params->segmentation_enabled);
  EXPECT_EQ(1, frame_header->delta_q_present);
  EXPECT_EQ(2, frame_header->delta_q_res);
  EXPECT_EQ(0, frame_header->delta_lf_present);
  EXPECT_EQ(0, frame_header->CodedLossless);
  // loop_filter_params()
  ASSERT_TRUE(frame_header->loop_filter_params != nullptr);
  EXPECT_THAT(frame_header->loop_filter_params->loop_filter_level,
              ::testing::ElementsAreArray({9, 9, 7, 11}));
  // cdef_params()
  ASSERT_TRUE(frame_header->cdef_params != nullptr);
  EXPECT_EQ(1, frame_header->cdef_params->cdef_damping_minus_3);
  EXPECT_EQ(1, frame_header->cdef_params->cdef_bits);
  // lr_params(): not enabled in the sequence
  ASSERT_TRUE(frame_header->lr_params != nullptr);
  EXPECT_EQ(0, frame_header->lr_params->UsesLr);
  EXPECT_EQ(TX_MODE_SELECT, frame_header->TxMode);
  EXPECT_EQ(0, frame_header->reference_select);
  EXPECT_EQ(0, frame_header->skip_mode_present);
  EXPECT_EQ(0, frame_header->reduced_tx_set);
  ASSERT_TRUE(frame_header->global_motion_params != nullptr);
  EXPECT_EQ(IDENTITY, frame_header->global_motion_params->GmType[LAST_FRAME]);
  // 97 bits, then byte_alignment()
  EXPECT_EQ(97, frame_header->header_size_bits);
}

TEST_F(Av1FrameHeaderParserTest, TestSampleHiddenInterFrame) {
  // the uncompressed_header() of the first 3 frames of
  // media/av1.420.8bit.bt709.ivf: a key frame, an inter frame (order hint
  // 4), and a hidden inter frame (order hint 2), whose skip mode params
  // need the order hints of the previous frames
  const uint8_t key_frame_buffer[] = {
      // clang-format off
      0x14, 0x00, 0x23, 0x48, 0x30, 0x92, 0x47, 0x2c,
      0x4b, 0x75, 0xc1, 0x05, 0x00
      // clang-format on
  };
  const uint8_t inter_frame_buffer[] = {
      // clang-format off
      0x21, 0x02, 0x70, 0x20, 0x00, 0x00, 0x01, 0xa4,
      0x40, 0x08, 0xa2, 0x5a, 0xe2, 0x8b, 0x82, 0xa0,
      0x00
      // clang-format on
  };
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x29, 0x01, 0x70, 0x40, 0x00, 0x10, 0x01, 0xa4,
      0xe8, 0x06, 0x9a, 0x78, 0x62, 0x80, 0x00, 0x70,
      0x00
      // clang-format on
  };
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };

  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(
          sequence_header_buffer, sizeof(sequence_header_buffer));
  ASSERT_TRUE(bitstream_parser_state.sequence_header != nullptr);
  auto key_frame = Av1FrameHeaderParser::ParseFrameHeader(
      key_frame_buffer, sizeof(key_frame_buffer), &bitstream_parser_state, 0,
      0);
  ASSERT_TRUE(key_frame != nullptr);
  // a shown key frame refreshes all the slots
  for (uint32_t i = 0; i < kNumRefFrames; i++) {
    EXPECT_EQ(1, bitstream_parser_state.RefValid[i]);
    EXPECT_EQ(KEY_FRAME, bitstream_parser_state.RefFrameType[i]);
    EXPECT_EQ(0, bitstream_parser_state.RefOrderHint[i]);
    EXPECT_EQ(176, bitstream_parser_state.RefUpscaledWidth[i]);
    EXPECT_EQ(144, bitstream_parser_state.RefFrameHeight[i]);
  }
  auto inter_frame = Av1FrameHeaderParser::ParseFrameHeader(
      inter_frame_buffer, sizeof(inter_frame_buffer), &bitstream_parser_state,
      0, 0);
  ASSERT_TRUE(inter_frame != nullptr);
  EXPECT_EQ(INTER_FRAME, inter_frame->frame_type);
  EXPECT_EQ(4, inter_frame->order_hint);
  EXPECT_EQ(2, inter_frame->refresh_frame_flags);
  EXPECT_EQ(4, bitstream_parser_state.RefOrderHint[1]);
  EXPECT_EQ(INTER_FRAME, bitstream_parser_state.RefFrameType[1]);
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      buffer, arraysize(buffer), &bitstream_parser_state, 0, 0);
  ASSERT_TRUE(frame_header != nullptr);

  EXPECT_EQ(INTER_FRAME, frame_header->frame_type);
  EXPECT_EQ(0, frame_header->FrameIsIntra);
  EXPECT_EQ(0, frame_header->show_frame);
  EXPECT_EQ(1, frame_header->showable_frame);
  EXPECT_EQ(0, frame_header->error_resilient_mode);
  EXPECT_EQ(1, frame_header->allow_screen_content_tools);
  EXPECT_EQ(0, frame_header->force_integer_mv);
  EXPECT_EQ(2, frame_header->order_hint);
  EXPECT_EQ(kPrimaryRefNone, frame_header->primary_ref_frame);
  EXPECT_EQ(4, frame_header->refresh_frame_flags);
  EXPECT_EQ(0, frame_header->frame_refs_short_signaling);
  EXPECT_THAT(frame_header->ref_frame_idx,
              ::testing::ElementsAreArray({0, 0, 0, 0, 1, 0, 0}));
  EXPECT_EQ(0, frame_header->allow_high_precision_mv);
  EXPECT_EQ(0, frame_header->is_filter_switchable);
  EXPECT_EQ(EIGHTTAP, frame_header->interpolation_filter);
  EXPECT_EQ(1, frame_header->is_motion_mode_switchable);
  EXPECT_EQ(1, frame_header->use_ref_frame_mvs);
  // BWDREF_FRAME (slot 1, order hint 4) is a backward reference
  EXPECT_EQ(0, frame_header->RefFrameSignBias[LAST_FRAME]);
  EXPECT_EQ(1, frame_header->RefFrameSignBias[BWDREF_FRAME]);
  EXPECT_EQ(157, frame_header->quantization_params->base_q_idx);
  EXPECT_EQ(TX_MODE_LARGEST, frame_header->TxMode);
  EXPECT_EQ(1, frame_header->reference_select);
  // forward LAST_FRAME (order hint 0), backward BWDREF_FRAME (order hint 4)
  EXPECT_EQ(1, frame_header->skipModeAllowed);
  EXPECT_EQ(1, frame_header->skip_mode_present);
  EXPECT_THAT(frame_header->SkipModeFrame,
              ::testing::ElementsAreArray({LAST_FRAME, BWDREF_FRAME}));
  EXPECT_EQ(1, frame_header->allow_warped_motion);
  EXPECT_EQ(0, frame_header->reduced_tx_set);
  for (uint32_t ref = LAST_FRAME; ref <= ALTREF_FRAME; ref++) {
    EXPECT_EQ(0, frame_header->global_motion_params->is_global[ref]);
  }
  EXPECT_EQ(132, frame_header->header_size_bits);
  // the frame went into slot 2
  EXPECT_EQ(2, bitstream_parser_state.RefOrderHint[2]);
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
  // a fresh state has no frame in slot 2
  EXPECT_FALSE(frame_header->IsFrameTypeKnown());
  EXPECT_EQ(0, frame_header->refresh_frame_flags);
}

TEST_F(Av1FrameHeaderParserTest, TestSampleShowExistingKeyFrame) {
  // frame_header_obu payload (show_existing_frame, frame_to_show_map_idx =
  // 2), with a (hidden) key frame in slot 2: the reference frame loading
  // process (Section 7.21) and a refresh of all the slots
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xa8};

  // fuzzer::conv: begin
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };
  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(
          sequence_header_buffer, sizeof(sequence_header_buffer));
  bitstream_parser_state.RefValid[2] = 1;
  bitstream_parser_state.RefFrameType[2] = KEY_FRAME;
  bitstream_parser_state.RefOrderHint[2] = 8;
  bitstream_parser_state.RefUpscaledWidth[2] = 176;
  bitstream_parser_state.RefFrameWidth[2] = 176;
  bitstream_parser_state.RefFrameHeight[2] = 144;
  bitstream_parser_state.RefRenderWidth[2] = 176;
  bitstream_parser_state.RefRenderHeight[2] = 144;
  bitstream_parser_state.SavedLoopFilterRefDeltas[2][LAST_FRAME] = 3;
  bitstream_parser_state.SavedFeatureEnabled[2][1][0] = 1;
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      buffer, arraysize(buffer), &bitstream_parser_state, 0, 0);
  // fuzzer::conv: end

  ASSERT_TRUE(frame_header != nullptr);

  EXPECT_EQ(1, frame_header->show_existing_frame);
  EXPECT_TRUE(frame_header->IsFrameTypeKnown());
  EXPECT_EQ(KEY_FRAME, frame_header->frame_type);
  EXPECT_EQ(0xff, frame_header->refresh_frame_flags);
  EXPECT_EQ(176, frame_header->FrameWidth);
  EXPECT_EQ(144, frame_header->FrameHeight);
  EXPECT_EQ(8, frame_header->OrderHint);
  for (uint32_t i = 0; i < kNumRefFrames; i++) {
    EXPECT_EQ(1, bitstream_parser_state.RefValid[i]);
    EXPECT_EQ(KEY_FRAME, bitstream_parser_state.RefFrameType[i]);
    EXPECT_EQ(8, bitstream_parser_state.RefOrderHint[i]);
    EXPECT_EQ(176, bitstream_parser_state.RefUpscaledWidth[i]);
    EXPECT_EQ(3, bitstream_parser_state.SavedLoopFilterRefDeltas[i][1]);
    EXPECT_EQ(1, bitstream_parser_state.SavedFeatureEnabled[i][1][0]);
  }
}

TEST_F(Av1FrameHeaderParserTest, TestSampleTemporalPointInfo) {
  // frame_obu payload: uncompressed_header() of a shown inter frame with
  // temporal_point_info() (media/av1.timing.ivf, second temporal unit)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x30, 0x04, 0x80, 0x7c, 0x01, 0x02, 0x00, 0x00,
      0x00, 0x1a, 0x50, 0x00, 0x41, 0x07, 0x02, 0x28,
      0xb8, 0x00, 0x28, 0x00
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
  ASSERT_TRUE(frame_header != nullptr);

  EXPECT_EQ(INTER_FRAME, frame_header->frame_type);
  EXPECT_EQ(1, frame_header->show_frame);
  EXPECT_EQ(1, frame_header->frame_presentation_time);
  EXPECT_EQ(1, frame_header->showable_frame);
  EXPECT_EQ(0, frame_header->error_resilient_mode);
  EXPECT_EQ(1, frame_header->order_hint);
  EXPECT_EQ(7, frame_header->primary_ref_frame);
  // decoder model: buffer_removal_time for the single operating point
  EXPECT_EQ(1, frame_header->buffer_removal_time_present_flag);
  ASSERT_EQ(1, frame_header->buffer_removal_time.size());
  EXPECT_EQ(1, frame_header->buffer_removal_time_coded[0]);
  EXPECT_EQ(2, frame_header->refresh_frame_flags);
  EXPECT_EQ(0, frame_header->reference_select);
  EXPECT_EQ(157, frame_header->header_size_bits);
}

TEST_F(Av1FrameHeaderParserTest, TestSampleShortSignaling) {
  // the uncompressed_header() of the first 3 frames of
  // media/av1.shortsig.ivf: a key frame, then 2 inter frames with
  // frame_refs_short_signaling, whose ref_frame_idx[] are derived from
  // last_frame_idx, gold_frame_idx, and the order hints (Section 7.8)
  const uint8_t key_frame_buffer[] = {
      // clang-format off
      0x10, 0x00, 0x86, 0xa0, 0x04, 0x10, 0x41, 0x08,
      0x04, 0x12
      // clang-format on
  };
  const uint8_t inter_frame_buffer[] = {
      // clang-format off
      0x30, 0x03, 0x80, 0xa3, 0x02, 0x94, 0x00, 0x20,
      0x82, 0x08, 0x0a, 0x08, 0x12, 0x80, 0x00
      // clang-format on
  };
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x30, 0x04, 0x01, 0x27, 0x02, 0x94, 0x00, 0x20,
      0x82, 0x08, 0x0a, 0x08, 0x12, 0x80, 0x00
      // clang-format on
  };
  // sequence_header_obu payload (aomenc --rt --cpu-used=10, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb4,
      0xf2, 0x00, 0x80
      // clang-format on
  };

  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(
          sequence_header_buffer, sizeof(sequence_header_buffer));
  ASSERT_TRUE(bitstream_parser_state.sequence_header != nullptr);
  EXPECT_EQ(0, bitstream_parser_state.sequence_header->enable_ref_frame_mvs);
  ASSERT_TRUE(Av1FrameHeaderParser::ParseFrameHeader(
                  key_frame_buffer, sizeof(key_frame_buffer),
                  &bitstream_parser_state, 0, 0) != nullptr);
  auto inter_frame = Av1FrameHeaderParser::ParseFrameHeader(
      inter_frame_buffer, sizeof(inter_frame_buffer), &bitstream_parser_state,
      0, 0);
  ASSERT_TRUE(inter_frame != nullptr);
  EXPECT_EQ(1, inter_frame->order_hint);
  EXPECT_EQ(1, inter_frame->frame_refs_short_signaling);
  EXPECT_EQ(0, inter_frame->last_frame_idx);
  EXPECT_EQ(6, inter_frame->gold_frame_idx);
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      buffer, arraysize(buffer), &bitstream_parser_state, 0, 0);
  ASSERT_TRUE(frame_header != nullptr);

  EXPECT_EQ(2, frame_header->order_hint);
  EXPECT_EQ(4, frame_header->refresh_frame_flags);
  EXPECT_EQ(1, frame_header->frame_refs_short_signaling);
  EXPECT_EQ(1, frame_header->last_frame_idx);
  EXPECT_EQ(6, frame_header->gold_frame_idx);
  // RefOrderHint[] = {0, 1, 0, 0, 0, 0, 0, 0}: no backward reference, and
  // LAST2..ALTREF take the unused slots with the latest (forward) order
  // hint, the last slot first (find_latest_forward() keeps the last of the
  // equal hints)
  EXPECT_THAT(frame_header->ref_frame_idx,
              ::testing::ElementsAreArray({1, 7, 5, 6, 4, 3, 2}));
}

TEST_F(Av1FrameHeaderParserTest, TestSampleFrameIds) {
  // the uncompressed_header() of the first 2 frames of
  // media/av1.tiles.er.ivf (error resilient mode with frame ids): a key
  // frame, then an inter frame with ref_order_hint[] and
  // delta_frame_id_minus_1[]
  const uint8_t key_frame_buffer[] = {
      // clang-format off
      0x14, 0x40, 0x40, 0x00, 0x68, 0xda, 0x81, 0x85,
      0x96, 0x52, 0x62, 0x5b, 0x82, 0x0a, 0xc0, 0x28
      // clang-format on
  };
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x25, 0x10, 0x11, 0x04, 0x02, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x05, 0xa3, 0x8a, 0x01, 0xb6,
      0xc6, 0x5c, 0x51, 0x75, 0x80, 0x40, 0x10
      // clang-format on
  };
  // sequence_header_obu payload (aomenc --error-resilient=1, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x7f, 0x03,
      0x6b, 0xe6, 0x01
      // clang-format on
  };

  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(
          sequence_header_buffer, sizeof(sequence_header_buffer));
  ASSERT_TRUE(bitstream_parser_state.sequence_header != nullptr);
  ASSERT_EQ(
      1, bitstream_parser_state.sequence_header->frame_id_numbers_present_flag);
  auto key_frame = Av1FrameHeaderParser::ParseFrameHeader(
      key_frame_buffer, sizeof(key_frame_buffer), &bitstream_parser_state, 0,
      0);
  ASSERT_TRUE(key_frame != nullptr);
  EXPECT_EQ(4112, key_frame->current_frame_id);
  EXPECT_EQ(2, key_frame->tile_info->TileCols);
  EXPECT_EQ(2, key_frame->tile_info->TileRows);
  EXPECT_EQ(4112, bitstream_parser_state.RefFrameId[0]);
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      buffer, arraysize(buffer), &bitstream_parser_state, 0, 0);
  ASSERT_TRUE(frame_header != nullptr);

  EXPECT_EQ(INTER_FRAME, frame_header->frame_type);
  EXPECT_EQ(1, frame_header->error_resilient_mode);
  EXPECT_EQ(4113, frame_header->current_frame_id);
  EXPECT_EQ(4, frame_header->order_hint);
  EXPECT_EQ(2, frame_header->refresh_frame_flags);
  EXPECT_THAT(frame_header->ref_order_hint,
              ::testing::ElementsAreArray({0, 0, 0, 0, 0, 0, 0, 0}));
  EXPECT_THAT(frame_header->delta_frame_id_minus_1,
              ::testing::ElementsAreArray({0, 0, 0, 0, 0, 0, 0}));
  // (current_frame_id + (1 << idLen) - DeltaFrameId) % (1 << idLen)
  EXPECT_THAT(
      frame_header->expectedFrameId,
      ::testing::ElementsAreArray({4112, 4112, 4112, 4112, 4112, 4112, 4112}));
  // error resilient: no primary reference frame, no ref frame mvs
  EXPECT_EQ(kPrimaryRefNone, frame_header->primary_ref_frame);
  EXPECT_EQ(0, frame_header->use_ref_frame_mvs);
  // 307 bits, then the trailing_bits() of the frame header OBU
  EXPECT_EQ(307, frame_header->header_size_bits);
  EXPECT_EQ(4113, bitstream_parser_state.RefFrameId[1]);
}

TEST_F(Av1FrameHeaderParserTest, TestNoSequenceHeader) {
  const uint8_t buffer[] = {0x14, 0x00, 0x23, 0x48};
  EXPECT_TRUE(Av1FrameHeaderParser::ParseFrameHeader(buffer, arraysize(buffer),
                                                     nullptr) == nullptr);
  Av1BitstreamParserState bitstream_parser_state;
  EXPECT_TRUE(Av1FrameHeaderParser::ParseFrameHeader(buffer, arraysize(buffer),
                                                     &bitstream_parser_state, 0,
                                                     0) == nullptr);
}

TEST_F(Av1FrameHeaderParserTest, TestTruncated) {
  // the key frame header, cut short
  const uint8_t buffer[] = {0x14, 0x00, 0x23, 0x48, 0x30, 0x92, 0x47, 0x2c};
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  ASSERT_TRUE(sequence_header != nullptr);
  EXPECT_TRUE(Av1FrameHeaderParser::ParseFrameHeader(
                  buffer, arraysize(buffer), sequence_header.get()) == nullptr);
}

namespace {
// get_relative_dist() exactly as Section 5.9.3 writes it, in signed
// arithmetic wide enough that nothing wraps
int64_t SpecGetRelativeDist(int64_t enable_order_hint, int64_t OrderHintBits,
                            int64_t a, int64_t b) {
  if (!enable_order_hint) {
    return 0;
  }
  int64_t diff = a - b;
  int64_t m = int64_t{1} << (OrderHintBits - 1);
  diff = (diff & (m - 1)) - (diff & m);
  return diff;
}
}  // namespace

TEST_F(Av1FrameHeaderParserTest, TestGetRelativeDistExhaustive) {
  // every order hint pair, for every OrderHintBits (Section 5.5.1: 1 to 8
  // when enable_order_hint is 1)
  for (uint32_t bits = 1; bits <= 8; bits++) {
    const int64_t m = int64_t{1} << (bits - 1);
    for (uint32_t a = 0; a <= 255; a++) {
      for (uint32_t b = 0; b <= 255; b++) {
        const int32_t dist =
            Av1FrameHeaderParser::GetRelativeDist(1, bits, a, b);
        ASSERT_EQ(SpecGetRelativeDist(1, bits, a, b), dist)
            << "OrderHintBits " << bits << " a " << a << " b " << b;
        // the same, without the masks: the one value in [-m, m) congruent
        // to a - b modulo 2 * m
        ASSERT_GE(dist, -m);
        ASSERT_LT(dist, m);
        ASSERT_EQ(0,
                  (static_cast<int64_t>(a) - static_cast<int64_t>(b) - dist) %
                      (2 * m));
      }
    }
  }
  // enable_order_hint 0 (and then OrderHintBits 0) always gives 0
  for (uint32_t a = 0; a <= 255; a++) {
    for (uint32_t b = 0; b <= 255; b++) {
      ASSERT_EQ(0, Av1FrameHeaderParser::GetRelativeDist(0, 0, a, b));
      ASSERT_EQ(0, Av1FrameHeaderParser::GetRelativeDist(0, 7, a, b));
    }
  }
  // hints far apart, and wrapped around
  EXPECT_EQ(-2, Av1FrameHeaderParser::GetRelativeDist(1, 7, 0, 2));
  EXPECT_EQ(2, Av1FrameHeaderParser::GetRelativeDist(1, 7, 1, 127));
  EXPECT_EQ(-64, Av1FrameHeaderParser::GetRelativeDist(1, 7, 0, 64));
  EXPECT_EQ(63, Av1FrameHeaderParser::GetRelativeDist(1, 7, 127, 64));
}

TEST_F(Av1FrameHeaderParserTest, TestShortSignalingFreshState) {
  // a fuzzer input (av1_frame_header_parser_fuzzer, round 2), padded with 5
  // zero bytes so that the rest of the header parses: an inter frame with
  // frame_refs_short_signaling, parsed with a fresh state. set_frame_refs()
  // (Section 7.8) calls get_relative_dist() with every RefOrderHint[] 0,
  // lower than OrderHint, where the subtraction used to wrap in uint32_t
  // (UBSan unsigned-integer-overflow).
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x2b, 0x3d, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00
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
  EXPECT_EQ(7, sequence_header->OrderHintBits);
  ASSERT_TRUE(frame_header != nullptr);

  EXPECT_EQ(INTER_FRAME, frame_header->frame_type);
  EXPECT_EQ(122, frame_header->order_hint);
  EXPECT_EQ(1, frame_header->frame_refs_short_signaling);
  EXPECT_EQ(6, frame_header->last_frame_idx);
  EXPECT_EQ(0, frame_header->gold_frame_idx);
  // get_relative_dist(0, 122) with 7 bits is 6: every slot is a backward
  // reference (shiftedOrderHints[] 64 + 6). ALTREF is the latest (the last
  // of the equal hints, slot 7), BWDREF and ALTREF2 the earliest unused
  // ones (slots 1 and 2), and LAST2 and LAST3, with no forward reference,
  // the earliest of all (slot 0).
  EXPECT_THAT(frame_header->ref_frame_idx,
              ::testing::ElementsAreArray({6, 0, 0, 0, 1, 2, 7}));
  EXPECT_THAT(frame_header->RefFrameSignBias,
              ::testing::ElementsAreArray({0, 1, 1, 1, 1, 1, 1, 1}));
  EXPECT_EQ(77, frame_header->header_size_bits);
}

}  // namespace av1obu
