/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_sequence_header_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1SequenceHeaderParserTest : public ::testing::Test {
 public:
  Av1SequenceHeaderParserTest() {}
  ~Av1SequenceHeaderParserTest() override {}
};

TEST_F(Av1SequenceHeaderParserTest, TestSampleProfile0Bt709) {
  // sequence_header_obu (libaom, 176x144, 8-bit 4:2:0, BT.709)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };

  // fuzzer::conv: begin
  auto sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sequence_header != nullptr);

  EXPECT_EQ(0, sequence_header->seq_profile);
  EXPECT_EQ(0, sequence_header->timing_info_present_flag);
  EXPECT_TRUE(sequence_header->timing_info == nullptr);
  EXPECT_EQ(0, sequence_header->decoder_model_info_present_flag);
  EXPECT_EQ(0, sequence_header->initial_display_delay_present_flag);
  EXPECT_EQ(0, sequence_header->still_picture);
  EXPECT_EQ(0, sequence_header->reduced_still_picture_header);
  EXPECT_EQ(0, sequence_header->operating_points_cnt_minus_1);
  EXPECT_THAT(sequence_header->operating_point_idc,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_level_idx, ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_tier, ::testing::ElementsAreArray({0}));
  EXPECT_EQ(7, sequence_header->frame_width_bits_minus_1);
  EXPECT_EQ(7, sequence_header->frame_height_bits_minus_1);
  EXPECT_EQ(175, sequence_header->max_frame_width_minus_1);
  EXPECT_EQ(143, sequence_header->max_frame_height_minus_1);
  EXPECT_EQ(176, sequence_header->GetMaxFrameWidth());
  EXPECT_EQ(144, sequence_header->GetMaxFrameHeight());
  EXPECT_EQ(0, sequence_header->frame_id_numbers_present_flag);
  EXPECT_EQ(0, sequence_header->use_128x128_superblock);
  EXPECT_EQ(1, sequence_header->enable_filter_intra);
  EXPECT_EQ(1, sequence_header->enable_intra_edge_filter);
  EXPECT_EQ(0, sequence_header->enable_interintra_compound);
  EXPECT_EQ(1, sequence_header->enable_masked_compound);
  EXPECT_EQ(1, sequence_header->enable_warped_motion);
  EXPECT_EQ(0, sequence_header->enable_dual_filter);
  EXPECT_EQ(1, sequence_header->enable_order_hint);
  EXPECT_EQ(0, sequence_header->enable_jnt_comp);
  EXPECT_EQ(1, sequence_header->enable_ref_frame_mvs);
  EXPECT_EQ(1, sequence_header->seq_choose_screen_content_tools);
  EXPECT_EQ(kSelectScreenContentTools,
            sequence_header->seq_force_screen_content_tools);
  EXPECT_EQ(1, sequence_header->seq_choose_integer_mv);
  EXPECT_EQ(kSelectIntegerMv, sequence_header->seq_force_integer_mv);
  EXPECT_EQ(6, sequence_header->order_hint_bits_minus_1);
  EXPECT_EQ(7, sequence_header->OrderHintBits);
  EXPECT_EQ(0, sequence_header->enable_superres);
  EXPECT_EQ(1, sequence_header->enable_cdef);
  EXPECT_EQ(0, sequence_header->film_grain_params_present);
  EXPECT_EQ(0, sequence_header->enable_restoration);
  ASSERT_TRUE(sequence_header->color_config != nullptr);
  EXPECT_EQ(0, sequence_header->color_config->high_bitdepth);
  EXPECT_EQ(0, sequence_header->color_config->mono_chrome);
  EXPECT_EQ(1, sequence_header->color_config->color_description_present_flag);
  EXPECT_EQ(CP_BT_709, sequence_header->color_config->color_primaries);
  EXPECT_EQ(TC_BT_709, sequence_header->color_config->transfer_characteristics);
  EXPECT_EQ(MC_BT_709, sequence_header->color_config->matrix_coefficients);
  EXPECT_EQ(0, sequence_header->color_config->color_range);
  EXPECT_EQ(1, sequence_header->color_config->subsampling_x);
  EXPECT_EQ(1, sequence_header->color_config->subsampling_y);
  EXPECT_EQ(CSP_UNKNOWN, sequence_header->color_config->chroma_sample_position);
  EXPECT_EQ(8, sequence_header->color_config->BitDepth);
}

TEST_F(Av1SequenceHeaderParserTest, TestSampleProfile0TenBitHdr) {
  // sequence_header_obu (libaom, 176x144, 10-bit 4:2:0, BT.2020 PQ)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0xa1, 0x22, 0x01, 0x20, 0x80
      // clang-format on
  };

  // fuzzer::conv: begin
  auto sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sequence_header != nullptr);

  EXPECT_EQ(0, sequence_header->seq_profile);
  EXPECT_EQ(0, sequence_header->still_picture);
  EXPECT_EQ(0, sequence_header->reduced_still_picture_header);
  EXPECT_EQ(0, sequence_header->operating_points_cnt_minus_1);
  EXPECT_THAT(sequence_header->operating_point_idc,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_level_idx, ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_tier, ::testing::ElementsAreArray({0}));
  EXPECT_EQ(7, sequence_header->frame_width_bits_minus_1);
  EXPECT_EQ(7, sequence_header->frame_height_bits_minus_1);
  EXPECT_EQ(175, sequence_header->max_frame_width_minus_1);
  EXPECT_EQ(143, sequence_header->max_frame_height_minus_1);
  EXPECT_EQ(176, sequence_header->GetMaxFrameWidth());
  EXPECT_EQ(144, sequence_header->GetMaxFrameHeight());
  EXPECT_EQ(0, sequence_header->frame_id_numbers_present_flag);
  EXPECT_EQ(0, sequence_header->use_128x128_superblock);
  EXPECT_EQ(1, sequence_header->enable_filter_intra);
  EXPECT_EQ(1, sequence_header->enable_intra_edge_filter);
  EXPECT_EQ(0, sequence_header->enable_interintra_compound);
  EXPECT_EQ(1, sequence_header->enable_masked_compound);
  EXPECT_EQ(1, sequence_header->enable_warped_motion);
  EXPECT_EQ(0, sequence_header->enable_dual_filter);
  EXPECT_EQ(1, sequence_header->enable_order_hint);
  EXPECT_EQ(0, sequence_header->enable_jnt_comp);
  EXPECT_EQ(1, sequence_header->enable_ref_frame_mvs);
  EXPECT_EQ(1, sequence_header->seq_choose_screen_content_tools);
  EXPECT_EQ(kSelectScreenContentTools,
            sequence_header->seq_force_screen_content_tools);
  EXPECT_EQ(1, sequence_header->seq_choose_integer_mv);
  EXPECT_EQ(kSelectIntegerMv, sequence_header->seq_force_integer_mv);
  EXPECT_EQ(6, sequence_header->order_hint_bits_minus_1);
  EXPECT_EQ(7, sequence_header->OrderHintBits);
  EXPECT_EQ(0, sequence_header->enable_superres);
  EXPECT_EQ(1, sequence_header->enable_cdef);
  EXPECT_EQ(0, sequence_header->film_grain_params_present);
  ASSERT_TRUE(sequence_header->color_config != nullptr);
  EXPECT_EQ(1, sequence_header->color_config->high_bitdepth);
  EXPECT_EQ(10, sequence_header->color_config->BitDepth);
  EXPECT_EQ(CP_BT_2020, sequence_header->color_config->color_primaries);
  EXPECT_EQ(TC_SMPTE_2084,
            sequence_header->color_config->transfer_characteristics);
  EXPECT_EQ(MC_BT_2020_NCL, sequence_header->color_config->matrix_coefficients);
  EXPECT_EQ(0, sequence_header->color_config->color_range);
  EXPECT_EQ(1, sequence_header->color_config->GetChromaFormatIdc());
}

TEST_F(Av1SequenceHeaderParserTest, TestSampleProfile1Yuv444) {
  // sequence_header_obu (libaom, 176x144, 8-bit 4:4:4)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x20, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x04
      // clang-format on
  };

  // fuzzer::conv: begin
  auto sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sequence_header != nullptr);

  EXPECT_EQ(1, sequence_header->seq_profile);
  EXPECT_EQ(0, sequence_header->still_picture);
  EXPECT_EQ(0, sequence_header->reduced_still_picture_header);
  EXPECT_EQ(0, sequence_header->operating_points_cnt_minus_1);
  EXPECT_THAT(sequence_header->operating_point_idc,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_level_idx, ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_tier, ::testing::ElementsAreArray({0}));
  EXPECT_EQ(7, sequence_header->frame_width_bits_minus_1);
  EXPECT_EQ(7, sequence_header->frame_height_bits_minus_1);
  EXPECT_EQ(175, sequence_header->max_frame_width_minus_1);
  EXPECT_EQ(143, sequence_header->max_frame_height_minus_1);
  EXPECT_EQ(176, sequence_header->GetMaxFrameWidth());
  EXPECT_EQ(144, sequence_header->GetMaxFrameHeight());
  EXPECT_EQ(0, sequence_header->frame_id_numbers_present_flag);
  EXPECT_EQ(0, sequence_header->use_128x128_superblock);
  EXPECT_EQ(1, sequence_header->enable_filter_intra);
  EXPECT_EQ(1, sequence_header->enable_intra_edge_filter);
  EXPECT_EQ(0, sequence_header->enable_interintra_compound);
  EXPECT_EQ(1, sequence_header->enable_masked_compound);
  EXPECT_EQ(1, sequence_header->enable_warped_motion);
  EXPECT_EQ(0, sequence_header->enable_dual_filter);
  EXPECT_EQ(1, sequence_header->enable_order_hint);
  EXPECT_EQ(0, sequence_header->enable_jnt_comp);
  EXPECT_EQ(1, sequence_header->enable_ref_frame_mvs);
  EXPECT_EQ(1, sequence_header->seq_choose_screen_content_tools);
  EXPECT_EQ(kSelectScreenContentTools,
            sequence_header->seq_force_screen_content_tools);
  EXPECT_EQ(1, sequence_header->seq_choose_integer_mv);
  EXPECT_EQ(kSelectIntegerMv, sequence_header->seq_force_integer_mv);
  EXPECT_EQ(6, sequence_header->order_hint_bits_minus_1);
  EXPECT_EQ(7, sequence_header->OrderHintBits);
  EXPECT_EQ(0, sequence_header->enable_superres);
  EXPECT_EQ(1, sequence_header->enable_cdef);
  EXPECT_EQ(0, sequence_header->film_grain_params_present);
  ASSERT_TRUE(sequence_header->color_config != nullptr);
  EXPECT_EQ(0, sequence_header->color_config->mono_chrome);
  EXPECT_EQ(0, sequence_header->color_config->color_description_present_flag);
  EXPECT_EQ(CP_UNSPECIFIED, sequence_header->color_config->color_primaries);
  EXPECT_EQ(0, sequence_header->color_config->subsampling_x);
  EXPECT_EQ(0, sequence_header->color_config->subsampling_y);
  EXPECT_EQ(3, sequence_header->color_config->GetChromaFormatIdc());
}

TEST_F(Av1SequenceHeaderParserTest, TestSampleMonochrome) {
  // sequence_header_obu (aomenc --monochrome, 176x144)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf3, 0x44
      // clang-format on
  };

  // fuzzer::conv: begin
  auto sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sequence_header != nullptr);

  EXPECT_EQ(0, sequence_header->seq_profile);
  EXPECT_EQ(0, sequence_header->still_picture);
  EXPECT_EQ(0, sequence_header->reduced_still_picture_header);
  EXPECT_EQ(0, sequence_header->operating_points_cnt_minus_1);
  EXPECT_THAT(sequence_header->operating_point_idc,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_level_idx, ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_tier, ::testing::ElementsAreArray({0}));
  EXPECT_EQ(7, sequence_header->frame_width_bits_minus_1);
  EXPECT_EQ(7, sequence_header->frame_height_bits_minus_1);
  EXPECT_EQ(175, sequence_header->max_frame_width_minus_1);
  EXPECT_EQ(143, sequence_header->max_frame_height_minus_1);
  EXPECT_EQ(176, sequence_header->GetMaxFrameWidth());
  EXPECT_EQ(144, sequence_header->GetMaxFrameHeight());
  EXPECT_EQ(0, sequence_header->frame_id_numbers_present_flag);
  EXPECT_EQ(0, sequence_header->use_128x128_superblock);
  EXPECT_EQ(1, sequence_header->enable_filter_intra);
  EXPECT_EQ(1, sequence_header->enable_intra_edge_filter);
  EXPECT_EQ(0, sequence_header->enable_interintra_compound);
  EXPECT_EQ(1, sequence_header->enable_masked_compound);
  EXPECT_EQ(1, sequence_header->enable_warped_motion);
  EXPECT_EQ(0, sequence_header->enable_dual_filter);
  EXPECT_EQ(1, sequence_header->enable_order_hint);
  EXPECT_EQ(0, sequence_header->enable_jnt_comp);
  EXPECT_EQ(1, sequence_header->enable_ref_frame_mvs);
  EXPECT_EQ(1, sequence_header->seq_choose_screen_content_tools);
  EXPECT_EQ(kSelectScreenContentTools,
            sequence_header->seq_force_screen_content_tools);
  EXPECT_EQ(1, sequence_header->seq_choose_integer_mv);
  EXPECT_EQ(kSelectIntegerMv, sequence_header->seq_force_integer_mv);
  EXPECT_EQ(6, sequence_header->order_hint_bits_minus_1);
  EXPECT_EQ(7, sequence_header->OrderHintBits);
  EXPECT_EQ(0, sequence_header->enable_superres);
  EXPECT_EQ(1, sequence_header->enable_cdef);
  EXPECT_EQ(0, sequence_header->film_grain_params_present);
  EXPECT_EQ(1, sequence_header->enable_restoration);
  ASSERT_TRUE(sequence_header->color_config != nullptr);
  EXPECT_EQ(1, sequence_header->color_config->mono_chrome);
  EXPECT_EQ(1, sequence_header->color_config->NumPlanes);
  EXPECT_EQ(0, sequence_header->color_config->color_range);
  EXPECT_EQ(0, sequence_header->color_config->GetChromaFormatIdc());
}

TEST_F(Av1SequenceHeaderParserTest, TestSampleTimingInfoDecoderModel) {
  // sequence_header_obu (aomenc --timing-info=model, 176x144)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
      0x79, 0x78, 0x00, 0x00, 0x00, 0x0a, 0x53, 0x00,
      0x00, 0x03, 0x5f, 0x91, 0x5f, 0x90, 0xbb, 0xbd,
      0x7c, 0x79, 0xb5, 0xf3, 0x00, 0x80
      // clang-format on
  };

  // fuzzer::conv: begin
  auto sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sequence_header != nullptr);

  EXPECT_EQ(0, sequence_header->seq_profile);
  EXPECT_EQ(1, sequence_header->timing_info_present_flag);
  ASSERT_TRUE(sequence_header->timing_info != nullptr);
  EXPECT_EQ(1, sequence_header->timing_info->num_units_in_display_tick);
  EXPECT_EQ(30, sequence_header->timing_info->time_scale);
  EXPECT_EQ(0, sequence_header->timing_info->equal_picture_interval);
  EXPECT_EQ(1, sequence_header->decoder_model_info_present_flag);
  ASSERT_TRUE(sequence_header->decoder_model_info != nullptr);
  EXPECT_EQ(15,
            sequence_header->decoder_model_info->buffer_delay_length_minus_1);
  EXPECT_EQ(1, sequence_header->decoder_model_info->num_units_in_decoding_tick);
  EXPECT_EQ(
      9,
      sequence_header->decoder_model_info->buffer_removal_time_length_minus_1);
  EXPECT_EQ(9, sequence_header->decoder_model_info
                   ->frame_presentation_time_length_minus_1);
  EXPECT_EQ(1, sequence_header->initial_display_delay_present_flag);
  EXPECT_THAT(sequence_header->decoder_model_present_for_this_op,
              ::testing::ElementsAreArray({1}));
  EXPECT_THAT(sequence_header->decoder_buffer_delay,
              ::testing::ElementsAreArray({45000}));
  EXPECT_THAT(sequence_header->encoder_buffer_delay,
              ::testing::ElementsAreArray({45000}));
  EXPECT_THAT(sequence_header->low_delay_mode_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->initial_display_delay_present_for_this_op,
              ::testing::ElementsAreArray({1}));
  EXPECT_THAT(sequence_header->initial_display_delay_minus_1,
              ::testing::ElementsAreArray({7}));
  EXPECT_EQ(0, sequence_header->still_picture);
  EXPECT_EQ(0, sequence_header->reduced_still_picture_header);
  EXPECT_EQ(0, sequence_header->operating_points_cnt_minus_1);
  EXPECT_THAT(sequence_header->operating_point_idc,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_level_idx, ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sequence_header->seq_tier, ::testing::ElementsAreArray({0}));
  EXPECT_EQ(7, sequence_header->frame_width_bits_minus_1);
  EXPECT_EQ(7, sequence_header->frame_height_bits_minus_1);
  EXPECT_EQ(175, sequence_header->max_frame_width_minus_1);
  EXPECT_EQ(143, sequence_header->max_frame_height_minus_1);
  EXPECT_EQ(176, sequence_header->GetMaxFrameWidth());
  EXPECT_EQ(144, sequence_header->GetMaxFrameHeight());
  EXPECT_EQ(0, sequence_header->frame_id_numbers_present_flag);
  EXPECT_EQ(0, sequence_header->use_128x128_superblock);
  EXPECT_EQ(1, sequence_header->enable_filter_intra);
  EXPECT_EQ(1, sequence_header->enable_intra_edge_filter);
  EXPECT_EQ(0, sequence_header->enable_interintra_compound);
  EXPECT_EQ(1, sequence_header->enable_masked_compound);
  EXPECT_EQ(1, sequence_header->enable_warped_motion);
  EXPECT_EQ(0, sequence_header->enable_dual_filter);
  EXPECT_EQ(1, sequence_header->enable_order_hint);
  EXPECT_EQ(0, sequence_header->enable_jnt_comp);
  EXPECT_EQ(1, sequence_header->enable_ref_frame_mvs);
  EXPECT_EQ(1, sequence_header->seq_choose_screen_content_tools);
  EXPECT_EQ(kSelectScreenContentTools,
            sequence_header->seq_force_screen_content_tools);
  EXPECT_EQ(1, sequence_header->seq_choose_integer_mv);
  EXPECT_EQ(kSelectIntegerMv, sequence_header->seq_force_integer_mv);
  EXPECT_EQ(6, sequence_header->order_hint_bits_minus_1);
  EXPECT_EQ(7, sequence_header->OrderHintBits);
  EXPECT_EQ(0, sequence_header->enable_superres);
  EXPECT_EQ(1, sequence_header->enable_cdef);
  EXPECT_EQ(0, sequence_header->film_grain_params_present);
  EXPECT_EQ(1, sequence_header->enable_restoration);
}

TEST_F(Av1SequenceHeaderParserTest, TestSampleReducedStillPictureHeader) {
  // sequence_header_obu (hand-made: still picture, reduced header, 640x480,
  // level 4.0) fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x1a, 0x26, 0x27, 0xfe, 0xfb, 0x62, 0x00
      // clang-format on
  };

  // fuzzer::conv: begin
  auto sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(buffer, arraysize(buffer));
  // fuzzer::conv: end

  EXPECT_TRUE(sequence_header != nullptr);

  EXPECT_EQ(0, sequence_header->seq_profile);
  EXPECT_EQ(1, sequence_header->still_picture);
  EXPECT_EQ(1, sequence_header->reduced_still_picture_header);
  EXPECT_THAT(sequence_header->seq_level_idx, ::testing::ElementsAreArray({8}));
  EXPECT_EQ(9, sequence_header->frame_width_bits_minus_1);
  EXPECT_EQ(8, sequence_header->frame_height_bits_minus_1);
  EXPECT_EQ(640, sequence_header->GetMaxFrameWidth());
  EXPECT_EQ(480, sequence_header->GetMaxFrameHeight());
  EXPECT_EQ(0, sequence_header->use_128x128_superblock);
  EXPECT_EQ(1, sequence_header->enable_filter_intra);
  EXPECT_EQ(1, sequence_header->enable_intra_edge_filter);
  EXPECT_EQ(0, sequence_header->enable_order_hint);
  EXPECT_EQ(0, sequence_header->OrderHintBits);
  EXPECT_EQ(kSelectScreenContentTools,
            sequence_header->seq_force_screen_content_tools);
  EXPECT_EQ(0, sequence_header->enable_superres);
  EXPECT_EQ(1, sequence_header->enable_cdef);
  EXPECT_EQ(1, sequence_header->enable_restoration);
  ASSERT_TRUE(sequence_header->color_config != nullptr);
  EXPECT_EQ(1, sequence_header->color_config->color_range);
  EXPECT_EQ(8, sequence_header->color_config->BitDepth);
  EXPECT_EQ(0, sequence_header->film_grain_params_present);
}

TEST_F(Av1SequenceHeaderParserTest, TestInvalid) {
  // seq_profile 3 (reserved)
  const uint8_t buffer1[] = {0x60, 0x00, 0x00, 0x03};
  EXPECT_TRUE(Av1SequenceHeaderParser::ParseSequenceHeader(
                  buffer1, arraysize(buffer1)) == nullptr);
  // truncated
  const uint8_t buffer2[] = {0x00, 0x00, 0x00, 0x03, 0xbd};
  EXPECT_TRUE(Av1SequenceHeaderParser::ParseSequenceHeader(
                  buffer2, arraysize(buffer2)) == nullptr);
}

}  // namespace av1obu
