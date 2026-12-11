/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_film_grain_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1FilmGrainParamsParserTest : public ::testing::Test {
 public:
  Av1FilmGrainParamsParserTest() {}
  ~Av1FilmGrainParamsParserTest() override {}
};

TEST_F(Av1FilmGrainParamsParserTest, TestSampleKeyFrame) {
  // film_grain_params() of a 4:2:0 key frame with luma and chroma scaling
  // points (aomenc --film-grain-test=1): bits 115-1004 of the first frame
  // OBU of media/av1.filmgrain.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0xd8, 0x57, 0xf0, 0x80, 0x00, 0xcc, 0x41, 0x0c,
      0x81, 0x4d, 0x01, 0x85, 0x41, 0xc4, 0x42, 0x1c,
      0x02, 0x94, 0x83, 0x0c, 0xc3, 0x8c, 0x84, 0x05,
      0x84, 0x7d, 0x44, 0xf5, 0x85, 0x95, 0xc2, 0x04,
      0x00, 0x05, 0x10, 0x07, 0x16, 0x0f, 0x1a, 0x16,
      0xa2, 0x1a, 0x68, 0x21, 0xaa, 0x2a, 0x34, 0x24,
      0x40, 0x00, 0x71, 0x80, 0xe1, 0x41, 0x09, 0x81,
      0x41, 0xa1, 0xb1, 0x81, 0xe9, 0xc2, 0x25, 0xc2,
      0xa6, 0xc3, 0xa0, 0x20, 0x11, 0xa0, 0x20, 0x20,
      0x0d, 0x39, 0x15, 0x60, 0x13, 0x74, 0xa0, 0x20,
      0x13, 0xe0, 0x20, 0x20, 0x17, 0x25, 0x98, 0xa0,
      0x16, 0xa1, 0xe9, 0xe0, 0x20, 0x14, 0x60, 0x20,
      0x20, 0x18, 0x67, 0xd9, 0xe0, 0x18, 0x23, 0x47,
      0x23, 0xdf, 0x00, 0x25, 0xcb, 0x80, 0x36, 0x40
      // clang-format on
  };

  // fuzzer::conv: begin
  auto film_grain_params = Av1FilmGrainParamsParser::ParseFilmGrainParams(
      buffer, arraysize(buffer), /* film_grain_params_present */ 1,
      /* show_frame */ 1, /* showable_frame */ 0, KEY_FRAME,
      /* mono_chrome */ 0, /* subsampling_x */ 1, /* subsampling_y */ 1,
      /* bitstream_parser_state */ nullptr);
  // fuzzer::conv: end

  ASSERT_TRUE(film_grain_params != nullptr);

  EXPECT_TRUE(film_grain_params->IsCoded());
  EXPECT_EQ(1, film_grain_params->apply_grain);
  EXPECT_EQ(45231, film_grain_params->grain_seed);
  // inferred for a key frame
  EXPECT_EQ(1, film_grain_params->update_grain);
  EXPECT_FALSE(film_grain_params->loaded);
  EXPECT_EQ(14, film_grain_params->num_y_points);
  EXPECT_THAT(film_grain_params->point_y_value,
              ::testing::ElementsAreArray({16, 25, 33, 41, 48, 56, 67, 82, 97,
                                           113, 128, 143, 158, 178}));
  EXPECT_THAT(film_grain_params->point_y_scaling,
              ::testing::ElementsAreArray({0, 136, 144, 160, 168, 136, 128, 144,
                                           152, 144, 176, 168, 176, 184}));
  EXPECT_EQ(0, film_grain_params->chroma_scaling_from_luma);
  EXPECT_EQ(8, film_grain_params->num_cb_points);
  EXPECT_THAT(film_grain_params->point_cb_value,
              ::testing::ElementsAreArray({16, 20, 28, 60, 90, 105, 134, 168}));
  EXPECT_THAT(
      film_grain_params->point_cb_scaling,
      ::testing::ElementsAreArray({0, 64, 88, 104, 136, 160, 168, 208}));
  EXPECT_EQ(9, film_grain_params->num_cr_points);
  EXPECT_THAT(
      film_grain_params->point_cr_value,
      ::testing::ElementsAreArray({16, 28, 56, 66, 80, 108, 122, 137, 169}));
  EXPECT_THAT(
      film_grain_params->point_cr_scaling,
      ::testing::ElementsAreArray({0, 96, 80, 96, 104, 96, 112, 112, 176}));
  EXPECT_EQ(3, film_grain_params->grain_scaling_minus_8);
  EXPECT_EQ(2, film_grain_params->ar_coeff_lag);
  EXPECT_THAT(film_grain_params->ar_coeffs_y_plus_128,
              ::testing::ElementsAreArray(
                  {128, 128, 70, 128, 128, 128, 52, 228, 85, 128, 77, 210}));
  EXPECT_THAT(film_grain_params->ar_coeffs_cb_plus_128,
              ::testing::ElementsAreArray({128, 128, 79, 128, 128, 128, 92, 150,
                                           98, 128, 90, 135, 167}));
  EXPECT_THAT(film_grain_params->ar_coeffs_cr_plus_128,
              ::testing::ElementsAreArray({128, 128, 81, 128, 128, 128, 97, 159,
                                           103, 128, 96, 141, 28}));
  EXPECT_EQ(2, film_grain_params->ar_coeff_shift_minus_6);
  EXPECT_EQ(0, film_grain_params->grain_scale_shift);
  EXPECT_EQ(247, film_grain_params->cb_mult);
  EXPECT_EQ(192, film_grain_params->cb_luma_mult);
  EXPECT_EQ(18, film_grain_params->cb_offset);
  EXPECT_EQ(229, film_grain_params->cr_mult);
  EXPECT_EQ(192, film_grain_params->cr_luma_mult);
  EXPECT_EQ(54, film_grain_params->cr_offset);
  EXPECT_EQ(0, film_grain_params->overlap_flag);
  EXPECT_EQ(1, film_grain_params->clip_to_restricted_range);
}

TEST_F(Av1FilmGrainParamsParserTest, TestSampleLumaOnly) {
  // film_grain_params() of a 4:2:0 key frame with luma scaling points only
  // (and ar_coeff_lag = 3): bits 115-378 of the first frame OBU of
  // media/av1.filmgrain.table.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x82, 0x69, 0x10, 0x00, 0xa7, 0xf8, 0xa0, 0x03,
      0xe0, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
      0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
      0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
      0x12
      // clang-format on
  };

  // fuzzer::conv: begin
  auto film_grain_params = Av1FilmGrainParamsParser::ParseFilmGrainParams(
      buffer, arraysize(buffer), /* film_grain_params_present */ 1,
      /* show_frame */ 1, /* showable_frame */ 0, KEY_FRAME,
      /* mono_chrome */ 0, /* subsampling_x */ 1, /* subsampling_y */ 1,
      /* bitstream_parser_state */ nullptr);
  // fuzzer::conv: end

  ASSERT_TRUE(film_grain_params != nullptr);

  EXPECT_EQ(1, film_grain_params->apply_grain);
  EXPECT_EQ(1234, film_grain_params->grain_seed);
  EXPECT_EQ(2, film_grain_params->num_y_points);
  EXPECT_THAT(film_grain_params->point_y_value,
              ::testing::ElementsAreArray({0, 255}));
  EXPECT_THAT(film_grain_params->point_y_scaling,
              ::testing::ElementsAreArray({20, 20}));
  EXPECT_EQ(0, film_grain_params->num_cb_points);
  EXPECT_EQ(0, film_grain_params->num_cr_points);
  EXPECT_EQ(3, film_grain_params->ar_coeff_lag);
  // numPosLuma = 2 * 3 * (3 + 1) = 24
  EXPECT_EQ(24, film_grain_params->ar_coeffs_y_plus_128.size());
  EXPECT_TRUE(film_grain_params->ar_coeffs_cb_plus_128.empty());
  EXPECT_TRUE(film_grain_params->ar_coeffs_cr_plus_128.empty());
  EXPECT_EQ(1, film_grain_params->ar_coeff_shift_minus_6);
  EXPECT_EQ(1, film_grain_params->overlap_flag);
  EXPECT_EQ(0, film_grain_params->clip_to_restricted_range);
}

TEST_F(Av1FilmGrainParamsParserTest, TestSampleLoadGrainParams) {
  // film_grain_params() of an inter frame that reuses the params of a
  // reference frame (update_grain = 0, film_grain_params_ref_idx = 1):
  // bits 153-173 of the frame OBU of the fourth temporal unit of
  // media/av1.filmgrain.table.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x96, 0x38, 0x88};

  // fuzzer::conv: begin
  // the film grain params saved with the frame in slot 1
  Av1BitstreamParserState bitstream_parser_state;
  auto ref_params =
      std::make_shared<Av1FilmGrainParamsParser::FilmGrainParamsState>();
  ref_params->apply_grain = 1;
  ref_params->update_grain = 1;
  ref_params->film_grain_params_ref_idx = 0;
  ref_params->grain_seed = 4615;
  ref_params->num_y_points = 2;
  ref_params->point_y_value = {0, 255};
  ref_params->point_y_scaling = {20, 20};
  ref_params->grain_scaling_minus_8 = 3;
  ref_params->ar_coeff_lag = 3;
  ref_params->overlap_flag = 1;
  bitstream_parser_state.RefGrainParams[1] = ref_params;
  auto film_grain_params = Av1FilmGrainParamsParser::ParseFilmGrainParams(
      buffer, arraysize(buffer), /* film_grain_params_present */ 1,
      /* show_frame */ 1, /* showable_frame */ 1, INTER_FRAME,
      /* mono_chrome */ 0, /* subsampling_x */ 1, /* subsampling_y */ 1,
      &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(film_grain_params != nullptr);

  EXPECT_TRUE(film_grain_params->loaded);
  EXPECT_EQ(1, film_grain_params->coded_film_grain_params_ref_idx);
  // grain_seed is not loaded
  EXPECT_EQ(11377, film_grain_params->grain_seed);
  // all the other syntax elements are loaded (including apply_grain,
  // update_grain, and film_grain_params_ref_idx)
  EXPECT_EQ(1, film_grain_params->apply_grain);
  EXPECT_EQ(1, film_grain_params->update_grain);
  EXPECT_EQ(0, film_grain_params->film_grain_params_ref_idx);
  EXPECT_EQ(2, film_grain_params->num_y_points);
  EXPECT_THAT(film_grain_params->point_y_value,
              ::testing::ElementsAreArray({0, 255}));
  EXPECT_EQ(3, film_grain_params->grain_scaling_minus_8);
  EXPECT_EQ(3, film_grain_params->ar_coeff_lag);
  EXPECT_EQ(1, film_grain_params->overlap_flag);
}

TEST_F(Av1FilmGrainParamsParserTest, TestLoadNoGrain) {
  // loading the params of a reference frame without film grain (a hidden
  // frame that is not showable resets its params): apply_grain is loaded
  // as 0, as in load_grain_params() (and libaom)
  const uint8_t buffer[] = {0x96, 0x38, 0x88};
  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.RefGrainParams[1] =
      std::make_shared<Av1FilmGrainParamsParser::FilmGrainParamsState>();
  auto film_grain_params = Av1FilmGrainParamsParser::ParseFilmGrainParams(
      buffer, arraysize(buffer), 1, 1, 1, INTER_FRAME, 0, 1, 1,
      &bitstream_parser_state);
  ASSERT_TRUE(film_grain_params != nullptr);
  EXPECT_TRUE(film_grain_params->loaded);
  EXPECT_EQ(0, film_grain_params->apply_grain);
  EXPECT_EQ(11377, film_grain_params->grain_seed);
  EXPECT_EQ(1, film_grain_params->coded_film_grain_params_ref_idx);
}

TEST_F(Av1FilmGrainParamsParserTest, TestNotCoded) {
  // a hidden, not showable frame: nothing is read
  const uint8_t buffer[] = {0xff};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto film_grain_params = Av1FilmGrainParamsParser::ParseFilmGrainParams(
      &bit_buffer, 1, 0, 0, INTER_FRAME, 0, 1, 1, nullptr);
  ASSERT_TRUE(film_grain_params != nullptr);
  EXPECT_FALSE(film_grain_params->IsCoded());
  EXPECT_EQ(8, bit_buffer.RemainingBitCount());
  EXPECT_EQ(0, film_grain_params->apply_grain);
}

TEST_F(Av1FilmGrainParamsParserTest, TestInvalidPoints) {
  // num_y_points = 2 with point_y_value[] = {255, 0}: not increasing
  const uint8_t buffer[] = {0x80, 0x00, 0x17, 0xf8, 0x00, 0x00, 0x00};
  EXPECT_TRUE(Av1FilmGrainParamsParser::ParseFilmGrainParams(
                  buffer, arraysize(buffer), 1, 1, 0, KEY_FRAME, 0, 1, 1,
                  nullptr) == nullptr);
}

}  // namespace av1obu
