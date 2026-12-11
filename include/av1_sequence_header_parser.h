/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "av1_color_config_parser.h"
#include "av1_common.h"
#include "av1_decoder_model_info_parser.h"
#include "av1_timing_info_parser.h"
#include "rtc_common.h"

namespace av1obu {

// A class for parsing out a sequence header OBU (`sequence_header_obu()`,
// as defined in Section 5.5.1 of the AV1 spec).
class Av1SequenceHeaderParser {
 public:
  // Section 6.4.1: "operating_points_cnt_minus_1 [...] f(5)"
  const static uint32_t kMaxOperatingPoints = 32;

  // The parsed state of the sequence header OBU.
  struct SequenceHeaderState {
    SequenceHeaderState() = default;
    ~SequenceHeaderState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SequenceHeaderState(const SequenceHeaderState&) = delete;
    SequenceHeaderState(SequenceHeaderState&&) = delete;
    SequenceHeaderState& operator=(const SequenceHeaderState&) = delete;
    SequenceHeaderState& operator=(SequenceHeaderState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t seq_profile = 0;
    uint32_t still_picture = 0;
    uint32_t reduced_still_picture_header = 0;
    uint32_t timing_info_present_flag = 0;
    std::unique_ptr<struct Av1TimingInfoParser::TimingInfoState> timing_info;
    uint32_t decoder_model_info_present_flag = 0;
    std::unique_ptr<struct Av1DecoderModelInfoParser::DecoderModelInfoState>
        decoder_model_info;
    uint32_t initial_display_delay_present_flag = 0;
    uint32_t operating_points_cnt_minus_1 = 0;
    std::vector<uint32_t> operating_point_idc;
    std::vector<uint32_t> seq_level_idx;
    std::vector<uint32_t> seq_tier;
    std::vector<uint32_t> decoder_model_present_for_this_op;
    // operating_parameters_info() (Section 5.5.5)
    std::vector<uint32_t> decoder_buffer_delay;
    std::vector<uint32_t> encoder_buffer_delay;
    std::vector<uint32_t> low_delay_mode_flag;
    std::vector<uint32_t> initial_display_delay_present_for_this_op;
    std::vector<uint32_t> initial_display_delay_minus_1;
    uint32_t frame_width_bits_minus_1 = 0;
    uint32_t frame_height_bits_minus_1 = 0;
    uint32_t max_frame_width_minus_1 = 0;
    uint32_t max_frame_height_minus_1 = 0;
    uint32_t frame_id_numbers_present_flag = 0;
    uint32_t delta_frame_id_length_minus_2 = 0;
    uint32_t additional_frame_id_length_minus_1 = 0;
    uint32_t use_128x128_superblock = 0;
    uint32_t enable_filter_intra = 0;
    uint32_t enable_intra_edge_filter = 0;
    uint32_t enable_interintra_compound = 0;
    uint32_t enable_masked_compound = 0;
    uint32_t enable_warped_motion = 0;
    uint32_t enable_dual_filter = 0;
    uint32_t enable_order_hint = 0;
    uint32_t enable_jnt_comp = 0;
    uint32_t enable_ref_frame_mvs = 0;
    uint32_t seq_choose_screen_content_tools = 0;
    uint32_t seq_force_screen_content_tools = kSelectScreenContentTools;
    uint32_t seq_choose_integer_mv = 0;
    uint32_t seq_force_integer_mv = kSelectIntegerMv;
    uint32_t order_hint_bits_minus_1 = 0;
    uint32_t enable_superres = 0;
    uint32_t enable_cdef = 0;
    uint32_t enable_restoration = 0;
    std::unique_ptr<struct Av1ColorConfigParser::ColorConfigState> color_config;
    uint32_t film_grain_params_present = 0;

    // derived values
    uint32_t OrderHintBits = 0;

    // helper functions
    uint32_t GetMaxFrameWidth() const noexcept {
      return max_frame_width_minus_1 + 1;
    }
    uint32_t GetMaxFrameHeight() const noexcept {
      return max_frame_height_minus_1 + 1;
    }
  };

  // Parse the sequence header OBU from the supplied buffer.
  static std::unique_ptr<SequenceHeaderState> ParseSequenceHeader(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<SequenceHeaderState> ParseSequenceHeader(
      BitBuffer* bit_buffer) noexcept;
};

}  // namespace av1obu
