/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_sequence_header_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_color_config_parser.h"
#include "av1_common.h"
#include "av1_decoder_model_info_parser.h"
#include "av1_timing_info_parser.h"

namespace av1obu {

// Parse the sequence header OBU from the supplied buffer.
std::unique_ptr<Av1SequenceHeaderParser::SequenceHeaderState>
Av1SequenceHeaderParser::ParseSequenceHeader(const uint8_t* data,
                                             size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseSequenceHeader(&bit_buffer);
}

std::unique_ptr<Av1SequenceHeaderParser::SequenceHeaderState>
Av1SequenceHeaderParser::ParseSequenceHeader(BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;

  // AV1 sequence_header_obu() parser.
  // Section 5.5.1 ("General sequence header OBU syntax") of the AV1 spec.
  auto sequence_header = std::make_unique<SequenceHeaderState>();

  // seq_profile  f(3)
  if (!bit_buffer->ReadBits(3, sequence_header->seq_profile)) {
    return nullptr;
  }
  // Section 6.4.1: "seq_profile: Values 3-7 are reserved."
  if (sequence_header->seq_profile > 2) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid seq_profile: %" PRIu32 "\n",
            sequence_header->seq_profile);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // still_picture  f(1)
  if (!bit_buffer->ReadBits(1, sequence_header->still_picture)) {
    return nullptr;
  }

  // reduced_still_picture_header  f(1)
  if (!bit_buffer->ReadBits(1, sequence_header->reduced_still_picture_header)) {
    return nullptr;
  }

  if (sequence_header->reduced_still_picture_header) {
    sequence_header->timing_info_present_flag = 0;
    sequence_header->decoder_model_info_present_flag = 0;
    sequence_header->initial_display_delay_present_flag = 0;
    sequence_header->operating_points_cnt_minus_1 = 0;
    sequence_header->operating_point_idc.push_back(0);
    // seq_level_idx[0]  f(5)
    if (!bit_buffer->ReadBits(5, bits_tmp)) {
      return nullptr;
    }
    sequence_header->seq_level_idx.push_back(bits_tmp);
    sequence_header->seq_tier.push_back(0);
    sequence_header->decoder_model_present_for_this_op.push_back(0);
    sequence_header->initial_display_delay_present_for_this_op.push_back(0);

  } else {
    // timing_info_present_flag  f(1)
    if (!bit_buffer->ReadBits(1, sequence_header->timing_info_present_flag)) {
      return nullptr;
    }

    if (sequence_header->timing_info_present_flag) {
      // timing_info()
      sequence_header->timing_info =
          Av1TimingInfoParser::ParseTimingInfo(bit_buffer);
      if (sequence_header->timing_info == nullptr) {
        return nullptr;
      }

      // decoder_model_info_present_flag  f(1)
      if (!bit_buffer->ReadBits(
              1, sequence_header->decoder_model_info_present_flag)) {
        return nullptr;
      }
      if (sequence_header->decoder_model_info_present_flag) {
        // decoder_model_info()
        sequence_header->decoder_model_info =
            Av1DecoderModelInfoParser::ParseDecoderModelInfo(bit_buffer);
        if (sequence_header->decoder_model_info == nullptr) {
          return nullptr;
        }
      }
    } else {
      sequence_header->decoder_model_info_present_flag = 0;
    }

    // initial_display_delay_present_flag  f(1)
    if (!bit_buffer->ReadBits(
            1, sequence_header->initial_display_delay_present_flag)) {
      return nullptr;
    }

    // operating_points_cnt_minus_1  f(5)
    if (!bit_buffer->ReadBits(5,
                              sequence_header->operating_points_cnt_minus_1)) {
      return nullptr;
    }

    for (uint32_t i = 0; i <= sequence_header->operating_points_cnt_minus_1;
         i++) {
      // operating_point_idc[i]  f(12)
      if (!bit_buffer->ReadBits(12, bits_tmp)) {
        return nullptr;
      }
      sequence_header->operating_point_idc.push_back(bits_tmp);

      // seq_level_idx[i]  f(5)
      uint32_t seq_level_idx;
      if (!bit_buffer->ReadBits(5, seq_level_idx)) {
        return nullptr;
      }
      sequence_header->seq_level_idx.push_back(seq_level_idx);

      if (seq_level_idx > 7) {
        // seq_tier[i]  f(1)
        if (!bit_buffer->ReadBits(1, bits_tmp)) {
          return nullptr;
        }
        sequence_header->seq_tier.push_back(bits_tmp);
      } else {
        sequence_header->seq_tier.push_back(0);
      }

      if (sequence_header->decoder_model_info_present_flag) {
        // decoder_model_present_for_this_op[i]  f(1)
        uint32_t decoder_model_present_for_this_op;
        if (!bit_buffer->ReadBits(1, decoder_model_present_for_this_op)) {
          return nullptr;
        }
        sequence_header->decoder_model_present_for_this_op.push_back(
            decoder_model_present_for_this_op);
        if (decoder_model_present_for_this_op) {
          // operating_parameters_info(i)
          // Section 5.5.5 ("Operating parameters info syntax").
          size_t n =
              sequence_header->decoder_model_info->buffer_delay_length_minus_1 +
              1;
          // decoder_buffer_delay[op]  f(n)
          if (!bit_buffer->ReadBits(n, bits_tmp)) {
            return nullptr;
          }
          sequence_header->decoder_buffer_delay.push_back(bits_tmp);
          // encoder_buffer_delay[op]  f(n)
          if (!bit_buffer->ReadBits(n, bits_tmp)) {
            return nullptr;
          }
          sequence_header->encoder_buffer_delay.push_back(bits_tmp);
          // low_delay_mode_flag[op]  f(1)
          if (!bit_buffer->ReadBits(1, bits_tmp)) {
            return nullptr;
          }
          sequence_header->low_delay_mode_flag.push_back(bits_tmp);
        } else {
          sequence_header->decoder_buffer_delay.push_back(0);
          sequence_header->encoder_buffer_delay.push_back(0);
          sequence_header->low_delay_mode_flag.push_back(0);
        }
      } else {
        sequence_header->decoder_model_present_for_this_op.push_back(0);
      }

      if (sequence_header->initial_display_delay_present_flag) {
        // initial_display_delay_present_for_this_op[i]  f(1)
        uint32_t initial_display_delay_present_for_this_op;
        if (!bit_buffer->ReadBits(1,
                                  initial_display_delay_present_for_this_op)) {
          return nullptr;
        }
        sequence_header->initial_display_delay_present_for_this_op.push_back(
            initial_display_delay_present_for_this_op);
        if (initial_display_delay_present_for_this_op) {
          // initial_display_delay_minus_1[i]  f(4)
          if (!bit_buffer->ReadBits(4, bits_tmp)) {
            return nullptr;
          }
          sequence_header->initial_display_delay_minus_1.push_back(bits_tmp);
        } else {
          sequence_header->initial_display_delay_minus_1.push_back(0);
        }
      } else {
        sequence_header->initial_display_delay_present_for_this_op.push_back(0);
      }
    }
  }

  // frame_width_bits_minus_1  f(4)
  if (!bit_buffer->ReadBits(4, sequence_header->frame_width_bits_minus_1)) {
    return nullptr;
  }

  // frame_height_bits_minus_1  f(4)
  if (!bit_buffer->ReadBits(4, sequence_header->frame_height_bits_minus_1)) {
    return nullptr;
  }

  // max_frame_width_minus_1  f(n)
  if (!bit_buffer->ReadBits(sequence_header->frame_width_bits_minus_1 + 1,
                            sequence_header->max_frame_width_minus_1)) {
    return nullptr;
  }

  // max_frame_height_minus_1  f(n)
  if (!bit_buffer->ReadBits(sequence_header->frame_height_bits_minus_1 + 1,
                            sequence_header->max_frame_height_minus_1)) {
    return nullptr;
  }

  if (sequence_header->reduced_still_picture_header) {
    sequence_header->frame_id_numbers_present_flag = 0;
  } else {
    // frame_id_numbers_present_flag  f(1)
    if (!bit_buffer->ReadBits(1,
                              sequence_header->frame_id_numbers_present_flag)) {
      return nullptr;
    }
  }

  if (sequence_header->frame_id_numbers_present_flag) {
    // delta_frame_id_length_minus_2  f(4)
    if (!bit_buffer->ReadBits(4,
                              sequence_header->delta_frame_id_length_minus_2)) {
      return nullptr;
    }

    // additional_frame_id_length_minus_1  f(3)
    if (!bit_buffer->ReadBits(
            3, sequence_header->additional_frame_id_length_minus_1)) {
      return nullptr;
    }
    // Section 6.8.2: "It is a requirement of bitstream conformance that
    // the number of bits needed to read display_frame_id does not exceed
    // 16. This is equivalent to the constraint that idLen <= 16."
    uint32_t id_len = sequence_header->additional_frame_id_length_minus_1 +
                      sequence_header->delta_frame_id_length_minus_2 + 3;
    if (id_len > 16) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid frame id length (idLen): %" PRIu32 "\n", id_len);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  // use_128x128_superblock  f(1)
  if (!bit_buffer->ReadBits(1, sequence_header->use_128x128_superblock)) {
    return nullptr;
  }

  // enable_filter_intra  f(1)
  if (!bit_buffer->ReadBits(1, sequence_header->enable_filter_intra)) {
    return nullptr;
  }

  // enable_intra_edge_filter  f(1)
  if (!bit_buffer->ReadBits(1, sequence_header->enable_intra_edge_filter)) {
    return nullptr;
  }

  if (sequence_header->reduced_still_picture_header) {
    sequence_header->enable_interintra_compound = 0;
    sequence_header->enable_masked_compound = 0;
    sequence_header->enable_warped_motion = 0;
    sequence_header->enable_dual_filter = 0;
    sequence_header->enable_order_hint = 0;
    sequence_header->enable_jnt_comp = 0;
    sequence_header->enable_ref_frame_mvs = 0;
    sequence_header->seq_force_screen_content_tools = kSelectScreenContentTools;
    sequence_header->seq_force_integer_mv = kSelectIntegerMv;
    sequence_header->OrderHintBits = 0;

  } else {
    // enable_interintra_compound  f(1)
    if (!bit_buffer->ReadBits(1, sequence_header->enable_interintra_compound)) {
      return nullptr;
    }

    // enable_masked_compound  f(1)
    if (!bit_buffer->ReadBits(1, sequence_header->enable_masked_compound)) {
      return nullptr;
    }

    // enable_warped_motion  f(1)
    if (!bit_buffer->ReadBits(1, sequence_header->enable_warped_motion)) {
      return nullptr;
    }

    // enable_dual_filter  f(1)
    if (!bit_buffer->ReadBits(1, sequence_header->enable_dual_filter)) {
      return nullptr;
    }

    // enable_order_hint  f(1)
    if (!bit_buffer->ReadBits(1, sequence_header->enable_order_hint)) {
      return nullptr;
    }

    if (sequence_header->enable_order_hint) {
      // enable_jnt_comp  f(1)
      if (!bit_buffer->ReadBits(1, sequence_header->enable_jnt_comp)) {
        return nullptr;
      }

      // enable_ref_frame_mvs  f(1)
      if (!bit_buffer->ReadBits(1, sequence_header->enable_ref_frame_mvs)) {
        return nullptr;
      }
    } else {
      sequence_header->enable_jnt_comp = 0;
      sequence_header->enable_ref_frame_mvs = 0;
    }

    // seq_choose_screen_content_tools  f(1)
    if (!bit_buffer->ReadBits(
            1, sequence_header->seq_choose_screen_content_tools)) {
      return nullptr;
    }

    if (sequence_header->seq_choose_screen_content_tools) {
      sequence_header->seq_force_screen_content_tools =
          kSelectScreenContentTools;
    } else {
      // seq_force_screen_content_tools  f(1)
      if (!bit_buffer->ReadBits(
              1, sequence_header->seq_force_screen_content_tools)) {
        return nullptr;
      }
    }

    if (sequence_header->seq_force_screen_content_tools > 0) {
      // seq_choose_integer_mv  f(1)
      if (!bit_buffer->ReadBits(1, sequence_header->seq_choose_integer_mv)) {
        return nullptr;
      }

      if (sequence_header->seq_choose_integer_mv) {
        sequence_header->seq_force_integer_mv = kSelectIntegerMv;
      } else {
        // seq_force_integer_mv  f(1)
        if (!bit_buffer->ReadBits(1, sequence_header->seq_force_integer_mv)) {
          return nullptr;
        }
      }
    } else {
      sequence_header->seq_force_integer_mv = kSelectIntegerMv;
    }

    if (sequence_header->enable_order_hint) {
      // order_hint_bits_minus_1  f(3)
      if (!bit_buffer->ReadBits(3, sequence_header->order_hint_bits_minus_1)) {
        return nullptr;
      }
      sequence_header->OrderHintBits =
          sequence_header->order_hint_bits_minus_1 + 1;
    } else {
      sequence_header->OrderHintBits = 0;
    }
  }

  // enable_superres  f(1)
  if (!bit_buffer->ReadBits(1, sequence_header->enable_superres)) {
    return nullptr;
  }

  // enable_cdef  f(1)
  if (!bit_buffer->ReadBits(1, sequence_header->enable_cdef)) {
    return nullptr;
  }

  // enable_restoration  f(1)
  if (!bit_buffer->ReadBits(1, sequence_header->enable_restoration)) {
    return nullptr;
  }

  // color_config()
  sequence_header->color_config = Av1ColorConfigParser::ParseColorConfig(
      bit_buffer, sequence_header->seq_profile);
  if (sequence_header->color_config == nullptr) {
    return nullptr;
  }

  // film_grain_params_present  f(1)
  if (!bit_buffer->ReadBits(1, sequence_header->film_grain_params_present)) {
    return nullptr;
  }

  return sequence_header;
}

#ifdef FDUMP_DEFINE
namespace {
void fdump_vector(FILE* outfp, int indent_level, const char* name,
                  const std::vector<uint32_t>& v) {
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "%s {", name);
  for (const uint32_t& item : v) {
    fprintf(outfp, " %" PRIu32, item);
  }
  fprintf(outfp, " }");
}
}  // namespace

void Av1SequenceHeaderParser::SequenceHeaderState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "sequence_header_obu {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "seq_profile: %" PRIu32, seq_profile);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "still_picture: %" PRIu32, still_picture);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "reduced_still_picture_header: %" PRIu32,
          reduced_still_picture_header);

  if (!reduced_still_picture_header) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "timing_info_present_flag: %" PRIu32,
            timing_info_present_flag);

    if (timing_info_present_flag && timing_info != nullptr) {
      fdump_indent_level(outfp, indent_level);
      timing_info->fdump(outfp, indent_level);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "decoder_model_info_present_flag: %" PRIu32,
              decoder_model_info_present_flag);

      if (decoder_model_info_present_flag && decoder_model_info != nullptr) {
        fdump_indent_level(outfp, indent_level);
        decoder_model_info->fdump(outfp, indent_level);
      }
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "initial_display_delay_present_flag: %" PRIu32,
            initial_display_delay_present_flag);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "operating_points_cnt_minus_1: %" PRIu32,
            operating_points_cnt_minus_1);

    fdump_vector(outfp, indent_level, "operating_point_idc",
                 operating_point_idc);
  }

  fdump_vector(outfp, indent_level, "seq_level_idx", seq_level_idx);

  if (!reduced_still_picture_header) {
    fdump_vector(outfp, indent_level, "seq_tier", seq_tier);

    if (decoder_model_info_present_flag) {
      fdump_vector(outfp, indent_level, "decoder_model_present_for_this_op",
                   decoder_model_present_for_this_op);
      fdump_vector(outfp, indent_level, "decoder_buffer_delay",
                   decoder_buffer_delay);
      fdump_vector(outfp, indent_level, "encoder_buffer_delay",
                   encoder_buffer_delay);
      fdump_vector(outfp, indent_level, "low_delay_mode_flag",
                   low_delay_mode_flag);
    }

    if (initial_display_delay_present_flag) {
      fdump_vector(outfp, indent_level,
                   "initial_display_delay_present_for_this_op",
                   initial_display_delay_present_for_this_op);
      fdump_vector(outfp, indent_level, "initial_display_delay_minus_1",
                   initial_display_delay_minus_1);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frame_width_bits_minus_1: %" PRIu32,
          frame_width_bits_minus_1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frame_height_bits_minus_1: %" PRIu32,
          frame_height_bits_minus_1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "max_frame_width_minus_1: %" PRIu32, max_frame_width_minus_1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "max_frame_height_minus_1: %" PRIu32,
          max_frame_height_minus_1);

  if (!reduced_still_picture_header) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_id_numbers_present_flag: %" PRIu32,
            frame_id_numbers_present_flag);
  }

  if (frame_id_numbers_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "delta_frame_id_length_minus_2: %" PRIu32,
            delta_frame_id_length_minus_2);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "additional_frame_id_length_minus_1: %" PRIu32,
            additional_frame_id_length_minus_1);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "use_128x128_superblock: %" PRIu32, use_128x128_superblock);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "enable_filter_intra: %" PRIu32, enable_filter_intra);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "enable_intra_edge_filter: %" PRIu32,
          enable_intra_edge_filter);

  if (!reduced_still_picture_header) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "enable_interintra_compound: %" PRIu32,
            enable_interintra_compound);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "enable_masked_compound: %" PRIu32, enable_masked_compound);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "enable_warped_motion: %" PRIu32, enable_warped_motion);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "enable_dual_filter: %" PRIu32, enable_dual_filter);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "enable_order_hint: %" PRIu32, enable_order_hint);

    if (enable_order_hint) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "enable_jnt_comp: %" PRIu32, enable_jnt_comp);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "enable_ref_frame_mvs: %" PRIu32, enable_ref_frame_mvs);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "seq_choose_screen_content_tools: %" PRIu32,
            seq_choose_screen_content_tools);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "seq_force_screen_content_tools: %" PRIu32,
            seq_force_screen_content_tools);

    if (seq_force_screen_content_tools > 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "seq_choose_integer_mv: %" PRIu32, seq_choose_integer_mv);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "seq_force_integer_mv: %" PRIu32, seq_force_integer_mv);

    if (enable_order_hint) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "order_hint_bits_minus_1: %" PRIu32,
              order_hint_bits_minus_1);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "enable_superres: %" PRIu32, enable_superres);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "enable_cdef: %" PRIu32, enable_cdef);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "enable_restoration: %" PRIu32, enable_restoration);

  if (color_config != nullptr) {
    fdump_indent_level(outfp, indent_level);
    color_config->fdump(outfp, indent_level);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "film_grain_params_present: %" PRIu32,
          film_grain_params_present);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "OrderHintBits: %" PRIu32, OrderHintBits);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
