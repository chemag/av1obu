/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_frame_header_parser.h"

#include <stdio.h>

#include <algorithm>
#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_bitstream_parser_state.h"
#include "av1_cdef_params_parser.h"
#include "av1_common.h"
#include "av1_film_grain_params_parser.h"
#include "av1_frame_size_parser.h"
#include "av1_global_motion_params_parser.h"
#include "av1_loop_filter_params_parser.h"
#include "av1_lr_params_parser.h"
#include "av1_quantization_params_parser.h"
#include "av1_segmentation_params_parser.h"
#include "av1_sequence_header_parser.h"
#include "av1_tile_info_parser.h"

namespace av1obu {

namespace {
const uint32_t kAllFrames = (1U << kNumRefFrames) - 1U;
}  // namespace

// get_relative_dist() (Section 5.9.3)
int32_t Av1FrameHeaderParser::GetRelativeDist(uint32_t enable_order_hint,
                                              uint32_t order_hint_bits,
                                              uint32_t a, uint32_t b) noexcept {
  if (!enable_order_hint || order_hint_bits == 0) {
    return 0;
  }
  // diff = a - b; m = 1 << (OrderHintBits - 1);
  // diff = (diff & (m - 1)) - (diff & m)
  // The spec subtracts in signed arithmetic, and masks the two's complement
  // bits of the (possibly negative) difference. Subtract in int64_t, which
  // holds the difference of any 2 uint32_t values, then take its low 32 bits
  // through an explicit (modular) cast, and mask those: no unsigned
  // subtraction wraps. The masks keep at most the low 8 bits (a and b are
  // order hints, OrderHintBits is at most 8), which are the same in any
  // two's complement width.
  const int64_t diff = static_cast<int64_t>(a) - static_cast<int64_t>(b);
  const uint32_t diff_bits = static_cast<uint32_t>(diff);
  const uint32_t m = 1U << (order_hint_bits - 1);
  return static_cast<int32_t>(diff_bits & (m - 1U)) -
         static_cast<int32_t>(diff_bits & m);
}

// Parse the frame header from the supplied buffer (fresh state).
std::unique_ptr<Av1FrameHeaderParser::FrameHeaderState>
Av1FrameHeaderParser::ParseFrameHeader(
    const uint8_t* data, size_t length,
    const Av1SequenceHeaderParser::SequenceHeaderState*
        sequence_header) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseFrameHeader(&bit_buffer, sequence_header);
}

std::unique_ptr<Av1FrameHeaderParser::FrameHeaderState>
Av1FrameHeaderParser::ParseFrameHeader(
    BitBuffer* bit_buffer, const Av1SequenceHeaderParser::SequenceHeaderState*
                               sequence_header) noexcept {
  Av1BitstreamParserState bitstream_parser_state;
  return ParseFrameHeaderInternal(bit_buffer, sequence_header,
                                  &bitstream_parser_state, 0, 0);
}

// Parse the frame header from the supplied buffer (bitstream state).
std::unique_ptr<Av1FrameHeaderParser::FrameHeaderState>
Av1FrameHeaderParser::ParseFrameHeader(
    const uint8_t* data, size_t length,
    Av1BitstreamParserState* bitstream_parser_state, uint32_t temporal_id,
    uint32_t spatial_id) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseFrameHeader(&bit_buffer, bitstream_parser_state, temporal_id,
                          spatial_id);
}

std::unique_ptr<Av1FrameHeaderParser::FrameHeaderState>
Av1FrameHeaderParser::ParseFrameHeader(
    BitBuffer* bit_buffer, Av1BitstreamParserState* bitstream_parser_state,
    uint32_t temporal_id, uint32_t spatial_id) noexcept {
  if (bitstream_parser_state == nullptr) {
    return nullptr;
  }
  return ParseFrameHeaderInternal(
      bit_buffer, bitstream_parser_state->sequence_header.get(),
      bitstream_parser_state, temporal_id, spatial_id);
}

std::unique_ptr<Av1FrameHeaderParser::FrameHeaderState>
Av1FrameHeaderParser::ParseFrameHeaderInternal(
    BitBuffer* bit_buffer,
    const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
    Av1BitstreamParserState* state, uint32_t temporal_id,
    uint32_t spatial_id) noexcept {
  // Section 7.5: "It is a requirement of bitstream conformance that a
  // sequence header OBU has been received before a frame header OBU."
  if (sequence_header == nullptr || sequence_header->color_config == nullptr) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: frame header without a sequence header\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  const auto* seq = sequence_header;
  const auto* color_config = seq->color_config.get();
  size_t start_byte_offset, start_bit_offset;
  bit_buffer->GetCurrentOffset(&start_byte_offset, &start_bit_offset);

  // AV1 uncompressed_header() parser.
  // Section 5.9.2 ("Uncompressed header syntax") of the AV1 spec.
  auto frame_header = std::make_unique<FrameHeaderState>();
  auto* fh = frame_header.get();

  // input parameters
  fh->reduced_still_picture_header = seq->reduced_still_picture_header;
  fh->decoder_model_info_present_flag = seq->decoder_model_info_present_flag;
  fh->equal_picture_interval = (seq->timing_info != nullptr)
                                   ? seq->timing_info->equal_picture_interval
                                   : 0;
  fh->frame_id_numbers_present_flag = seq->frame_id_numbers_present_flag;
  fh->seq_force_screen_content_tools = seq->seq_force_screen_content_tools;
  fh->seq_force_integer_mv = seq->seq_force_integer_mv;
  fh->enable_order_hint = seq->enable_order_hint;
  fh->OrderHintBits = seq->OrderHintBits;
  fh->enable_ref_frame_mvs = seq->enable_ref_frame_mvs;
  fh->enable_warped_motion = seq->enable_warped_motion;
  fh->film_grain_params_present = seq->film_grain_params_present;
  fh->temporal_id = temporal_id;
  fh->spatial_id = spatial_id;

  uint32_t id_len = 0;
  if (seq->frame_id_numbers_present_flag) {
    id_len = seq->additional_frame_id_length_minus_1 +
             seq->delta_frame_id_length_minus_2 + 3;
  }
  // temporal_point_info() length
  size_t frame_presentation_time_length = 0;
  if (seq->decoder_model_info != nullptr) {
    frame_presentation_time_length =
        seq->decoder_model_info->frame_presentation_time_length_minus_1 + 1;
  }
  bool has_temporal_point_info =
      (fh->decoder_model_info_present_flag && !fh->equal_picture_interval);

  if (seq->reduced_still_picture_header) {
    fh->show_existing_frame = 0;
    fh->frame_type = KEY_FRAME;
    fh->FrameIsIntra = 1;
    fh->show_frame = 1;
    fh->showable_frame = 0;

  } else {
    // show_existing_frame  f(1)
    if (!bit_buffer->ReadBits(1, fh->show_existing_frame)) {
      return nullptr;
    }

    if (fh->show_existing_frame) {
      // frame_to_show_map_idx  f(3)
      if (!bit_buffer->ReadBits(3, fh->frame_to_show_map_idx)) {
        return nullptr;
      }
      if (has_temporal_point_info) {
        // temporal_point_info()
        // frame_presentation_time  f(n)
        if (!bit_buffer->ReadBits(frame_presentation_time_length,
                                  fh->frame_presentation_time)) {
          return nullptr;
        }
      }
      fh->refresh_frame_flags = 0;
      if (seq->frame_id_numbers_present_flag) {
        // display_frame_id  f(idLen)
        if (!bit_buffer->ReadBits(id_len, fh->display_frame_id)) {
          return nullptr;
        }
      }
      // Section 6.8.2: "It is a requirement of bitstream conformance that
      // RefValid[ frame_to_show_map_idx ] is equal to 1." Without it (e.g.
      // a stream that does not start with a key frame), frame_type is not
      // known.
      uint32_t idx = fh->frame_to_show_map_idx;
      fh->show_existing_frame_ref_valid = (state->RefValid[idx] != 0);
      if (fh->show_existing_frame_ref_valid) {
        fh->frame_type = state->RefFrameType[idx];
        fh->FrameIsIntra =
            (fh->frame_type == INTRA_ONLY_FRAME || fh->frame_type == KEY_FRAME)
                ? 1
                : 0;
        fh->UpscaledWidth = state->RefUpscaledWidth[idx];
        fh->FrameWidth = state->RefFrameWidth[idx];
        fh->FrameHeight = state->RefFrameHeight[idx];
        fh->RenderWidth = state->RefRenderWidth[idx];
        fh->RenderHeight = state->RefRenderHeight[idx];
        fh->MiCols = state->RefMiCols[idx];
        fh->MiRows = state->RefMiRows[idx];
        fh->OrderHint = state->RefOrderHint[idx];
        if (fh->frame_type == KEY_FRAME) {
          fh->refresh_frame_flags = kAllFrames;
          // reference frame loading process (Section 7.21)
          fh->current_frame_id = state->RefFrameId[idx];
          for (uint32_t ref = LAST_FRAME; ref <= ALTREF_FRAME; ref++) {
            fh->OrderHints[ref] = state->SavedOrderHints[idx][ref];
          }
        }
      }
      if (seq->film_grain_params_present) {
        // load_grain_params( frame_to_show_map_idx )
        fh->film_grain_params = state->RefGrainParams[idx];
      }
      fh->header_size_bits = 0;
      // reference frame update process (Section 7.20), after the loading
      // process (Section 7.21) for a key frame
      if (fh->show_existing_frame_ref_valid && fh->frame_type == KEY_FRAME) {
        UpdateReferenceFrames(fh, seq, state);
      }
      size_t byte_offset, bit_offset;
      bit_buffer->GetCurrentOffset(&byte_offset, &bit_offset);
      fh->header_size_bits =
          (byte_offset - start_byte_offset) * 8 + bit_offset - start_bit_offset;
      return frame_header;
    }

    // frame_type  f(2)
    if (!bit_buffer->ReadBits(2, fh->frame_type)) {
      return nullptr;
    }
    fh->FrameIsIntra =
        (fh->frame_type == INTRA_ONLY_FRAME || fh->frame_type == KEY_FRAME) ? 1
                                                                            : 0;

    // show_frame  f(1)
    if (!bit_buffer->ReadBits(1, fh->show_frame)) {
      return nullptr;
    }

    if (fh->show_frame && has_temporal_point_info) {
      // temporal_point_info()
      // frame_presentation_time  f(n)
      if (!bit_buffer->ReadBits(frame_presentation_time_length,
                                fh->frame_presentation_time)) {
        return nullptr;
      }
    }

    if (fh->show_frame) {
      fh->showable_frame = (fh->frame_type != KEY_FRAME) ? 1 : 0;
    } else {
      // showable_frame  f(1)
      if (!bit_buffer->ReadBits(1, fh->showable_frame)) {
        return nullptr;
      }
    }

    if (fh->frame_type == SWITCH_FRAME ||
        (fh->frame_type == KEY_FRAME && fh->show_frame)) {
      fh->error_resilient_mode = 1;
    } else {
      // error_resilient_mode  f(1)
      if (!bit_buffer->ReadBits(1, fh->error_resilient_mode)) {
        return nullptr;
      }
    }
  }

  if (fh->frame_type == KEY_FRAME && fh->show_frame) {
    for (uint32_t i = 0; i < kNumRefFrames; i++) {
      state->RefValid[i] = 0;
      state->RefOrderHint[i] = 0;
    }
    for (uint32_t i = 0; i < kRefsPerFrame; i++) {
      state->OrderHints[LAST_FRAME + i] = 0;
    }
  }

  // disable_cdf_update  f(1)
  if (!bit_buffer->ReadBits(1, fh->disable_cdf_update)) {
    return nullptr;
  }

  if (seq->seq_force_screen_content_tools == kSelectScreenContentTools) {
    // allow_screen_content_tools  f(1)
    if (!bit_buffer->ReadBits(1, fh->allow_screen_content_tools)) {
      return nullptr;
    }
  } else {
    fh->allow_screen_content_tools = seq->seq_force_screen_content_tools;
  }

  if (fh->allow_screen_content_tools) {
    if (seq->seq_force_integer_mv == kSelectIntegerMv) {
      // force_integer_mv  f(1)
      if (!bit_buffer->ReadBits(1, fh->force_integer_mv)) {
        return nullptr;
      }
    } else {
      fh->force_integer_mv = seq->seq_force_integer_mv;
    }
  } else {
    fh->force_integer_mv = 0;
  }
  fh->force_integer_mv_coded = fh->force_integer_mv;
  if (fh->FrameIsIntra) {
    fh->force_integer_mv = 1;
  }

  if (seq->frame_id_numbers_present_flag) {
    // current_frame_id  f(idLen)
    if (!bit_buffer->ReadBits(id_len, fh->current_frame_id)) {
      return nullptr;
    }
    // mark_ref_frames( idLen ) (Section 5.9.4)
    uint32_t diff_len = seq->delta_frame_id_length_minus_2 + 2;
    uint32_t cur = fh->current_frame_id;
    for (uint32_t i = 0; i < kNumRefFrames; i++) {
      uint32_t ref_id = state->RefFrameId[i];
      if (cur > (1u << diff_len)) {
        if (ref_id > cur || ref_id < (cur - (1u << diff_len))) {
          state->RefValid[i] = 0;
        }
      } else {
        if (ref_id > cur &&
            ref_id < ((1u << id_len) + cur - (1u << diff_len))) {
          state->RefValid[i] = 0;
        }
      }
    }
  } else {
    fh->current_frame_id = 0;
  }

  if (fh->frame_type == SWITCH_FRAME) {
    fh->frame_size_override_flag = 1;
  } else if (seq->reduced_still_picture_header) {
    fh->frame_size_override_flag = 0;
  } else {
    // frame_size_override_flag  f(1)
    if (!bit_buffer->ReadBits(1, fh->frame_size_override_flag)) {
      return nullptr;
    }
  }

  // order_hint  f(OrderHintBits)
  if (!ReadF(bit_buffer, seq->OrderHintBits, fh->order_hint)) {
    return nullptr;
  }
  fh->OrderHint = fh->order_hint;

  if (fh->FrameIsIntra || fh->error_resilient_mode) {
    fh->primary_ref_frame = kPrimaryRefNone;
  } else {
    // primary_ref_frame  f(3)
    if (!bit_buffer->ReadBits(3, fh->primary_ref_frame)) {
      return nullptr;
    }
  }

  if (seq->decoder_model_info_present_flag) {
    // buffer_removal_time_present_flag  f(1)
    if (!bit_buffer->ReadBits(1, fh->buffer_removal_time_present_flag)) {
      return nullptr;
    }
    if (fh->buffer_removal_time_present_flag) {
      for (uint32_t op_num = 0; op_num <= seq->operating_points_cnt_minus_1;
           op_num++) {
        uint32_t value = 0;
        uint32_t coded = 0;
        if (op_num < seq->decoder_model_present_for_this_op.size() &&
            seq->decoder_model_present_for_this_op[op_num]) {
          uint32_t op_pt_idc = seq->operating_point_idc[op_num];
          uint32_t in_temporal_layer = (op_pt_idc >> temporal_id) & 1U;
          uint32_t in_spatial_layer = (op_pt_idc >> (spatial_id + 8U)) & 1U;
          if (op_pt_idc == 0 || (in_temporal_layer && in_spatial_layer)) {
            // buffer_removal_time[opNum]  f(n)
            size_t n =
                seq->decoder_model_info->buffer_removal_time_length_minus_1 + 1;
            if (!bit_buffer->ReadBits(n, value)) {
              return nullptr;
            }
            coded = 1;
          }
        }
        fh->buffer_removal_time.push_back(value);
        fh->buffer_removal_time_coded.push_back(coded);
      }
    }
  }

  fh->allow_high_precision_mv = 0;
  fh->use_ref_frame_mvs = 0;
  fh->allow_intrabc = 0;

  if (fh->frame_type == SWITCH_FRAME ||
      (fh->frame_type == KEY_FRAME && fh->show_frame)) {
    fh->refresh_frame_flags = kAllFrames;
  } else {
    // refresh_frame_flags  f(8)
    if (!bit_buffer->ReadBits(8, fh->refresh_frame_flags)) {
      return nullptr;
    }
  }
  // Section 6.8.2: "If frame_type is equal to INTRA_ONLY_FRAME, it is a
  // requirement of bitstream conformance that refresh_frame_flags is not
  // equal to 0xFF."
  if (fh->frame_type == INTRA_ONLY_FRAME &&
      fh->refresh_frame_flags == kAllFrames) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid refresh_frame_flags: 0xFF in an intra-only frame\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  if (!fh->FrameIsIntra || fh->refresh_frame_flags != kAllFrames) {
    if (fh->error_resilient_mode && seq->enable_order_hint) {
      for (uint32_t i = 0; i < kNumRefFrames; i++) {
        // ref_order_hint[i]  f(OrderHintBits)
        if (!ReadF(bit_buffer, seq->OrderHintBits, fh->ref_order_hint[i])) {
          return nullptr;
        }
        if (fh->ref_order_hint[i] != state->RefOrderHint[i]) {
          state->RefValid[i] = 0;
          // Annex C ("Error resilience behavior"), "Decoder consequences of
          // processable frames":
          // "When the syntax element ref_order_hint[ i ] is read,
          // RefOrderHint[ i ] is set equal to ref_order_hint[ i ]."
          state->RefOrderHint[i] = fh->ref_order_hint[i];
        }
      }
    }
  }

  if (fh->FrameIsIntra) {
    // frame_size()
    // render_size()
    fh->frame_size = Av1FrameSizeParser::ParseFrameSize(
        bit_buffer, seq, fh->frame_size_override_flag);
    if (fh->frame_size == nullptr) {
      return nullptr;
    }
    if (fh->allow_screen_content_tools &&
        fh->frame_size->UpscaledWidth == fh->frame_size->FrameWidth) {
      // allow_intrabc  f(1)
      if (!bit_buffer->ReadBits(1, fh->allow_intrabc)) {
        return nullptr;
      }
    }

  } else {
    if (!seq->enable_order_hint) {
      fh->frame_refs_short_signaling = 0;
    } else {
      // frame_refs_short_signaling  f(1)
      if (!bit_buffer->ReadBits(1, fh->frame_refs_short_signaling)) {
        return nullptr;
      }
      if (fh->frame_refs_short_signaling) {
        // last_frame_idx  f(3)
        if (!bit_buffer->ReadBits(3, fh->last_frame_idx)) {
          return nullptr;
        }
        // gold_frame_idx  f(3)
        if (!bit_buffer->ReadBits(3, fh->gold_frame_idx)) {
          return nullptr;
        }
        // set_frame_refs()
        SetFrameRefs(fh, state);
      }
    }
    fh->ref_frame_idx.resize(kRefsPerFrame);
    for (uint32_t i = 0; i < kRefsPerFrame; i++) {
      if (!fh->frame_refs_short_signaling) {
        // ref_frame_idx[i]  f(3)
        if (!bit_buffer->ReadBits(3, fh->ref_frame_idx[i])) {
          return nullptr;
        }
      }
      if (seq->frame_id_numbers_present_flag) {
        // delta_frame_id_minus_1  f(n)
        uint32_t delta_frame_id_minus_1;
        if (!bit_buffer->ReadBits(seq->delta_frame_id_length_minus_2 + 2,
                                  delta_frame_id_minus_1)) {
          return nullptr;
        }
        fh->delta_frame_id_minus_1.push_back(delta_frame_id_minus_1);
        uint32_t delta_frame_id = delta_frame_id_minus_1 + 1;
        fh->expectedFrameId.push_back(
            (fh->current_frame_id + (1u << id_len) - delta_frame_id) %
            (1u << id_len));
      }
    }
    if (fh->frame_size_override_flag && !fh->error_resilient_mode) {
      // frame_size_with_refs()
      fh->frame_size = Av1FrameSizeParser::ParseFrameSizeWithRefs(
          bit_buffer, seq, fh->frame_size_override_flag, fh->ref_frame_idx,
          state);
    } else {
      // frame_size()
      // render_size()
      fh->frame_size = Av1FrameSizeParser::ParseFrameSize(
          bit_buffer, seq, fh->frame_size_override_flag);
    }
    if (fh->frame_size == nullptr) {
      return nullptr;
    }
    if (fh->force_integer_mv) {
      fh->allow_high_precision_mv = 0;
    } else {
      // allow_high_precision_mv  f(1)
      if (!bit_buffer->ReadBits(1, fh->allow_high_precision_mv)) {
        return nullptr;
      }
    }
    // read_interpolation_filter()
    // is_filter_switchable  f(1)
    if (!bit_buffer->ReadBits(1, fh->is_filter_switchable)) {
      return nullptr;
    }
    if (fh->is_filter_switchable == 1) {
      fh->interpolation_filter = SWITCHABLE;
    } else {
      // interpolation_filter  f(2)
      if (!bit_buffer->ReadBits(2, fh->interpolation_filter)) {
        return nullptr;
      }
    }
    // is_motion_mode_switchable  f(1)
    if (!bit_buffer->ReadBits(1, fh->is_motion_mode_switchable)) {
      return nullptr;
    }
    if (fh->error_resilient_mode || !seq->enable_ref_frame_mvs) {
      fh->use_ref_frame_mvs = 0;
    } else {
      // use_ref_frame_mvs  f(1)
      if (!bit_buffer->ReadBits(1, fh->use_ref_frame_mvs)) {
        return nullptr;
      }
    }
    for (uint32_t i = 0; i < kRefsPerFrame; i++) {
      uint32_t ref_frame = LAST_FRAME + i;
      uint32_t hint = state->RefOrderHint[fh->ref_frame_idx[i]];
      state->OrderHints[ref_frame] = hint;
      if (!seq->enable_order_hint) {
        fh->RefFrameSignBias[ref_frame] = 0;
      } else {
        fh->RefFrameSignBias[ref_frame] =
            (GetRelativeDist(seq->enable_order_hint, seq->OrderHintBits, hint,
                             fh->OrderHint) > 0)
                ? 1
                : 0;
      }
    }
  }
  fh->OrderHints = state->OrderHints;

  // the frame size
  fh->UpscaledWidth = fh->frame_size->UpscaledWidth;
  fh->FrameWidth = fh->frame_size->FrameWidth;
  fh->FrameHeight = fh->frame_size->FrameHeight;
  fh->RenderWidth = fh->frame_size->RenderWidth;
  fh->RenderHeight = fh->frame_size->RenderHeight;
  fh->MiCols = fh->frame_size->MiCols;
  fh->MiRows = fh->frame_size->MiRows;

  if (seq->reduced_still_picture_header || fh->disable_cdf_update) {
    fh->disable_frame_end_update_cdf = 1;
  } else {
    // disable_frame_end_update_cdf  f(1)
    if (!bit_buffer->ReadBits(1, fh->disable_frame_end_update_cdf)) {
      return nullptr;
    }
  }

  // the state that the header parsing loads from the previous frame
  SegmentationFeatureArray prev_feature_enabled = {};
  SegmentationFeatureArray prev_feature_data = {};
  LoopFilterRefDeltasArray prev_ref_deltas = GetDefaultLoopFilterRefDeltas();
  LoopFilterModeDeltasArray prev_mode_deltas = {0, 0};
  GmParamsArray prev_gm_params = GetDefaultGmParams();
  if (fh->primary_ref_frame == kPrimaryRefNone) {
    // init_non_coeff_cdfs()
    // setup_past_independence(): the defaults above
  } else {
    // load_cdfs( ref_frame_idx[ primary_ref_frame ] )
    // load_previous()
    uint32_t prev_frame = fh->ref_frame_idx[fh->primary_ref_frame];
    prev_gm_params = state->SavedGmParams[prev_frame];
    // load_loop_filter_params( prevFrame )
    prev_ref_deltas = state->SavedLoopFilterRefDeltas[prev_frame];
    prev_mode_deltas = state->SavedLoopFilterModeDeltas[prev_frame];
    // load_segmentation_params( prevFrame )
    prev_feature_enabled = state->SavedFeatureEnabled[prev_frame];
    prev_feature_data = state->SavedFeatureData[prev_frame];
  }
  // if ( use_ref_frame_mvs == 1 ) motion_field_estimation(): not needed to
  // parse the header

  // tile_info()
  fh->tile_info = Av1TileInfoParser::ParseTileInfo(
      bit_buffer, fh->MiCols, fh->MiRows, seq->use_128x128_superblock);
  if (fh->tile_info == nullptr) {
    return nullptr;
  }

  // quantization_params()
  fh->quantization_params =
      Av1QuantizationParamsParser::ParseQuantizationParams(
          bit_buffer, color_config->NumPlanes,
          color_config->separate_uv_delta_q);
  if (fh->quantization_params == nullptr) {
    return nullptr;
  }

  // segmentation_params()
  fh->segmentation_params =
      Av1SegmentationParamsParser::ParseSegmentationParams(
          bit_buffer, fh->primary_ref_frame, prev_feature_enabled,
          prev_feature_data);
  if (fh->segmentation_params == nullptr) {
    return nullptr;
  }

  // delta_q_params()
  // Section 5.9.17 ("Quantizer index delta parameters syntax").
  fh->delta_q_res = 0;
  fh->delta_q_present = 0;
  if (fh->quantization_params->base_q_idx > 0) {
    // delta_q_present  f(1)
    if (!bit_buffer->ReadBits(1, fh->delta_q_present)) {
      return nullptr;
    }
  }
  if (fh->delta_q_present) {
    // delta_q_res  f(2)
    if (!bit_buffer->ReadBits(2, fh->delta_q_res)) {
      return nullptr;
    }
  }

  // delta_lf_params()
  // Section 5.9.18 ("Loop filter delta parameters syntax").
  fh->delta_lf_present = 0;
  fh->delta_lf_res = 0;
  fh->delta_lf_multi = 0;
  if (fh->delta_q_present) {
    if (!fh->allow_intrabc) {
      // delta_lf_present  f(1)
      if (!bit_buffer->ReadBits(1, fh->delta_lf_present)) {
        return nullptr;
      }
    }
    if (fh->delta_lf_present) {
      // delta_lf_res  f(2)
      if (!bit_buffer->ReadBits(2, fh->delta_lf_res)) {
        return nullptr;
      }
      // delta_lf_multi  f(1)
      if (!bit_buffer->ReadBits(1, fh->delta_lf_multi)) {
        return nullptr;
      }
    }
  }

  // if ( primary_ref_frame == PRIMARY_REF_NONE ) init_coeff_cdfs( ) else
  // load_previous_segment_ids( ): not needed to parse the header
  const auto* qp = fh->quantization_params.get();
  const auto* sp = fh->segmentation_params.get();
  fh->CodedLossless = 1;
  for (uint32_t segment_id = 0; segment_id < kMaxSegments; segment_id++) {
    // qindex = get_qindex( 1, segmentId ) (Section 7.12.2)
    int32_t qindex = static_cast<int32_t>(qp->base_q_idx);
    if (sp->SegFeatureActiveIdx(segment_id, kSegLvlAltQ)) {
      qindex += sp->FeatureData[segment_id][kSegLvlAltQ];
      qindex = std::max(0, std::min(255, qindex));
    }
    fh->LosslessArray[segment_id] =
        (qindex == 0 && qp->DeltaQYDc == 0 && qp->DeltaQUAc == 0 &&
         qp->DeltaQUDc == 0 && qp->DeltaQVAc == 0 && qp->DeltaQVDc == 0)
            ? 1
            : 0;
    if (!fh->LosslessArray[segment_id]) {
      fh->CodedLossless = 0;
    }
  }
  fh->AllLossless =
      (fh->CodedLossless && (fh->FrameWidth == fh->UpscaledWidth)) ? 1 : 0;

  // loop_filter_params()
  fh->loop_filter_params = Av1LoopFilterParamsParser::ParseLoopFilterParams(
      bit_buffer, color_config->NumPlanes, fh->CodedLossless, fh->allow_intrabc,
      prev_ref_deltas, prev_mode_deltas);
  if (fh->loop_filter_params == nullptr) {
    return nullptr;
  }

  // cdef_params()
  fh->cdef_params = Av1CdefParamsParser::ParseCdefParams(
      bit_buffer, color_config->NumPlanes, fh->CodedLossless, fh->allow_intrabc,
      seq->enable_cdef);
  if (fh->cdef_params == nullptr) {
    return nullptr;
  }

  // lr_params()
  fh->lr_params = Av1LrParamsParser::ParseLrParams(
      bit_buffer, color_config->NumPlanes, fh->AllLossless, fh->allow_intrabc,
      seq->enable_restoration, seq->use_128x128_superblock,
      color_config->subsampling_x, color_config->subsampling_y);
  if (fh->lr_params == nullptr) {
    return nullptr;
  }

  // read_tx_mode()
  // Section 5.9.21 ("TX mode syntax").
  if (fh->CodedLossless == 1) {
    fh->TxMode = ONLY_4X4;
  } else {
    // tx_mode_select  f(1)
    if (!bit_buffer->ReadBits(1, fh->tx_mode_select)) {
      return nullptr;
    }
    fh->TxMode = fh->tx_mode_select ? TX_MODE_SELECT : TX_MODE_LARGEST;
  }

  // frame_reference_mode()
  // Section 5.9.23 ("Frame reference mode syntax").
  if (fh->FrameIsIntra) {
    fh->reference_select = 0;
  } else {
    // reference_select  f(1)
    if (!bit_buffer->ReadBits(1, fh->reference_select)) {
      return nullptr;
    }
  }

  // skip_mode_params()
  if (!ParseSkipModeParams(bit_buffer, fh, state)) {
    return nullptr;
  }

  if (fh->FrameIsIntra || fh->error_resilient_mode ||
      !seq->enable_warped_motion) {
    fh->allow_warped_motion = 0;
  } else {
    // allow_warped_motion  f(1)
    if (!bit_buffer->ReadBits(1, fh->allow_warped_motion)) {
      return nullptr;
    }
  }

  // reduced_tx_set  f(1)
  if (!bit_buffer->ReadBits(1, fh->reduced_tx_set)) {
    return nullptr;
  }

  // global_motion_params()
  fh->global_motion_params =
      Av1GlobalMotionParamsParser::ParseGlobalMotionParams(
          bit_buffer, fh->FrameIsIntra, fh->allow_high_precision_mv,
          prev_gm_params);
  if (fh->global_motion_params == nullptr) {
    return nullptr;
  }

  // film_grain_params()
  std::unique_ptr<Av1FilmGrainParamsParser::FilmGrainParamsState> film_grain =
      Av1FilmGrainParamsParser::ParseFilmGrainParams(
          bit_buffer, seq->film_grain_params_present, fh->show_frame,
          fh->showable_frame, fh->frame_type, color_config->mono_chrome,
          color_config->subsampling_x, color_config->subsampling_y, state);
  if (film_grain == nullptr) {
    return nullptr;
  }
  fh->film_grain_params = std::move(film_grain);

  size_t byte_offset, bit_offset;
  bit_buffer->GetCurrentOffset(&byte_offset, &bit_offset);
  fh->header_size_bits =
      (byte_offset - start_byte_offset) * 8 + bit_offset - start_bit_offset;

  // reference frame update process (Section 7.20). This is done at the
  // end of the frame decoding (decode_frame_wrapup()), but the header is
  // all that a later frame header needs.
  UpdateReferenceFrames(fh, seq, state);

  return frame_header;
}

void Av1FrameHeaderParser::SetFrameRefs(
    FrameHeaderState* fh, const Av1BitstreamParserState* state) noexcept {
  // Section 7.8 ("Set frame refs process").
  // Ref_Frame_List[]
  static const uint32_t kRefFrameList[kRefsPerFrame - 2] = {
      LAST2_FRAME, LAST3_FRAME, BWDREF_FRAME, ALTREF2_FRAME, ALTREF_FRAME};
  int32_t ref_frame_idx[kRefsPerFrame];
  for (uint32_t i = 0; i < kRefsPerFrame; i++) {
    ref_frame_idx[i] = -1;
  }
  ref_frame_idx[LAST_FRAME - LAST_FRAME] =
      static_cast<int32_t>(fh->last_frame_idx);
  ref_frame_idx[GOLDEN_FRAME - LAST_FRAME] =
      static_cast<int32_t>(fh->gold_frame_idx);
  bool used_frame[kNumRefFrames] = {};
  used_frame[fh->last_frame_idx] = true;
  used_frame[fh->gold_frame_idx] = true;

  int32_t cur_frame_hint = static_cast<int32_t>(1U << (fh->OrderHintBits - 1));
  int32_t shifted_order_hints[kNumRefFrames];
  for (uint32_t i = 0; i < kNumRefFrames; i++) {
    shifted_order_hints[i] =
        cur_frame_hint + GetRelativeDist(fh->enable_order_hint,
                                         fh->OrderHintBits,
                                         state->RefOrderHint[i], fh->OrderHint);
  }
  // Section 7.8: "It is a requirement of bitstream conformance that
  // lastOrderHint is strictly less than curFrameHint" (and the same for
  // goldOrderHint). A violation does not change what is parsed.

  // find_latest_backward()
  int32_t ref = -1;
  int32_t latest_order_hint = 0;
  for (uint32_t i = 0; i < kNumRefFrames; i++) {
    int32_t hint = shifted_order_hints[i];
    if (!used_frame[i] && hint >= cur_frame_hint &&
        (ref < 0 || hint >= latest_order_hint)) {
      ref = static_cast<int32_t>(i);
      latest_order_hint = hint;
    }
  }
  if (ref >= 0) {
    ref_frame_idx[ALTREF_FRAME - LAST_FRAME] = ref;
    used_frame[ref] = true;
  }

  // find_earliest_backward(), for BWDREF_FRAME and then ALTREF2_FRAME
  const uint32_t backward_refs[2] = {BWDREF_FRAME, ALTREF2_FRAME};
  for (uint32_t ref_frame : backward_refs) {
    ref = -1;
    int32_t earliest_order_hint = 0;
    for (uint32_t i = 0; i < kNumRefFrames; i++) {
      int32_t hint = shifted_order_hints[i];
      if (!used_frame[i] && hint >= cur_frame_hint &&
          (ref < 0 || hint < earliest_order_hint)) {
        ref = static_cast<int32_t>(i);
        earliest_order_hint = hint;
      }
    }
    if (ref >= 0) {
      ref_frame_idx[ref_frame - LAST_FRAME] = ref;
      used_frame[ref] = true;
    }
  }

  for (uint32_t i = 0; i < kRefsPerFrame - 2; i++) {
    uint32_t ref_frame = kRefFrameList[i];
    if (ref_frame_idx[ref_frame - LAST_FRAME] < 0) {
      // find_latest_forward()
      ref = -1;
      for (uint32_t j = 0; j < kNumRefFrames; j++) {
        int32_t hint = shifted_order_hints[j];
        if (!used_frame[j] && hint < cur_frame_hint &&
            (ref < 0 || hint >= latest_order_hint)) {
          ref = static_cast<int32_t>(j);
          latest_order_hint = hint;
        }
      }
      if (ref >= 0) {
        ref_frame_idx[ref_frame - LAST_FRAME] = ref;
        used_frame[ref] = true;
      }
    }
  }

  // the remaining references get the one with the earliest order hint
  ref = -1;
  int32_t earliest_order_hint = 0;
  for (uint32_t i = 0; i < kNumRefFrames; i++) {
    int32_t hint = shifted_order_hints[i];
    if (ref < 0 || hint < earliest_order_hint) {
      ref = static_cast<int32_t>(i);
      earliest_order_hint = hint;
    }
  }
  fh->ref_frame_idx.resize(kRefsPerFrame);
  for (uint32_t i = 0; i < kRefsPerFrame; i++) {
    if (ref_frame_idx[i] < 0) {
      ref_frame_idx[i] = ref;
    }
    fh->ref_frame_idx[i] = static_cast<uint32_t>(ref_frame_idx[i]);
  }
}

bool Av1FrameHeaderParser::ParseSkipModeParams(
    BitBuffer* bit_buffer, FrameHeaderState* fh,
    const Av1BitstreamParserState* state) noexcept {
  // Section 5.9.22 ("Skip mode params syntax").
  auto dist = [fh](uint32_t a, uint32_t b) {
    return GetRelativeDist(fh->enable_order_hint, fh->OrderHintBits, a, b);
  };
  if (fh->FrameIsIntra || !fh->reference_select || !fh->enable_order_hint) {
    fh->skipModeAllowed = 0;
  } else {
    int32_t forward_idx = -1;
    int32_t backward_idx = -1;
    uint32_t forward_hint = 0;
    uint32_t backward_hint = 0;
    for (uint32_t i = 0; i < kRefsPerFrame; i++) {
      uint32_t ref_hint = state->RefOrderHint[fh->ref_frame_idx[i]];
      if (dist(ref_hint, fh->OrderHint) < 0) {
        if (forward_idx < 0 || dist(ref_hint, forward_hint) > 0) {
          forward_idx = static_cast<int32_t>(i);
          forward_hint = ref_hint;
        }
      } else if (dist(ref_hint, fh->OrderHint) > 0) {
        if (backward_idx < 0 || dist(ref_hint, backward_hint) < 0) {
          backward_idx = static_cast<int32_t>(i);
          backward_hint = ref_hint;
        }
      }
    }
    if (forward_idx < 0) {
      fh->skipModeAllowed = 0;
    } else if (backward_idx >= 0) {
      fh->skipModeAllowed = 1;
      fh->SkipModeFrame[0] = static_cast<uint32_t>(
          LAST_FRAME + std::min(forward_idx, backward_idx));
      fh->SkipModeFrame[1] = static_cast<uint32_t>(
          LAST_FRAME + std::max(forward_idx, backward_idx));
    } else {
      int32_t second_forward_idx = -1;
      uint32_t second_forward_hint = 0;
      for (uint32_t i = 0; i < kRefsPerFrame; i++) {
        uint32_t ref_hint = state->RefOrderHint[fh->ref_frame_idx[i]];
        if (dist(ref_hint, forward_hint) < 0) {
          if (second_forward_idx < 0 ||
              dist(ref_hint, second_forward_hint) > 0) {
            second_forward_idx = static_cast<int32_t>(i);
            second_forward_hint = ref_hint;
          }
        }
      }
      if (second_forward_idx < 0) {
        fh->skipModeAllowed = 0;
      } else {
        fh->skipModeAllowed = 1;
        fh->SkipModeFrame[0] = static_cast<uint32_t>(
            LAST_FRAME + std::min(forward_idx, second_forward_idx));
        fh->SkipModeFrame[1] = static_cast<uint32_t>(
            LAST_FRAME + std::max(forward_idx, second_forward_idx));
      }
    }
  }
  if (fh->skipModeAllowed) {
    // skip_mode_present  f(1)
    if (!bit_buffer->ReadBits(1, fh->skip_mode_present)) {
      return false;
    }
  } else {
    fh->skip_mode_present = 0;
  }
  return true;
}

void Av1FrameHeaderParser::UpdateReferenceFrames(
    const FrameHeaderState* fh,
    const Av1SequenceHeaderParser::SequenceHeaderState* seq,
    Av1BitstreamParserState* state) noexcept {
  if (fh->show_existing_frame) {
    // a shown key frame: the reference frame loading process (Section
    // 7.21) loads everything from frame_to_show_map_idx, and the update
    // process saves it into every slot (refresh_frame_flags is allFrames)
    uint32_t idx = fh->frame_to_show_map_idx;
    for (uint32_t i = 0; i < kNumRefFrames; i++) {
      if (i == idx || !((fh->refresh_frame_flags >> i) & 1U)) {
        continue;
      }
      state->RefValid[i] = 1;
      state->RefFrameId[i] = state->RefFrameId[idx];
      state->RefFrameType[i] = state->RefFrameType[idx];
      state->RefOrderHint[i] = state->RefOrderHint[idx];
      state->RefUpscaledWidth[i] = state->RefUpscaledWidth[idx];
      state->RefFrameWidth[i] = state->RefFrameWidth[idx];
      state->RefFrameHeight[i] = state->RefFrameHeight[idx];
      state->RefRenderWidth[i] = state->RefRenderWidth[idx];
      state->RefRenderHeight[i] = state->RefRenderHeight[idx];
      state->RefMiCols[i] = state->RefMiCols[idx];
      state->RefMiRows[i] = state->RefMiRows[idx];
      state->SavedOrderHints[i] = state->SavedOrderHints[idx];
      state->SavedGmParams[i] = state->SavedGmParams[idx];
      state->SavedLoopFilterRefDeltas[i] = state->SavedLoopFilterRefDeltas[idx];
      state->SavedLoopFilterModeDeltas[i] =
          state->SavedLoopFilterModeDeltas[idx];
      state->SavedFeatureEnabled[i] = state->SavedFeatureEnabled[idx];
      state->SavedFeatureData[i] = state->SavedFeatureData[idx];
      if (seq->film_grain_params_present) {
        state->RefGrainParams[i] = state->RefGrainParams[idx];
      }
    }
    state->OrderHints = fh->OrderHints;
    return;
  }

  for (uint32_t i = 0; i < kNumRefFrames; i++) {
    if (!((fh->refresh_frame_flags >> i) & 1U)) {
      continue;
    }
    state->RefValid[i] = 1;
    state->RefFrameId[i] = fh->current_frame_id;
    state->RefUpscaledWidth[i] = fh->UpscaledWidth;
    state->RefFrameWidth[i] = fh->FrameWidth;
    state->RefFrameHeight[i] = fh->FrameHeight;
    state->RefRenderWidth[i] = fh->RenderWidth;
    state->RefRenderHeight[i] = fh->RenderHeight;
    state->RefMiCols[i] = fh->MiCols;
    state->RefMiRows[i] = fh->MiRows;
    state->RefFrameType[i] = fh->frame_type;
    state->RefOrderHint[i] = fh->OrderHint;
    state->SavedOrderHints[i] = fh->OrderHints;
    state->SavedGmParams[i] = fh->global_motion_params->gm_params;
    // save_grain_params( i )
    if (seq->film_grain_params_present) {
      state->RefGrainParams[i] = fh->film_grain_params;
    }
    // save_loop_filter_params( i )
    state->SavedLoopFilterRefDeltas[i] =
        fh->loop_filter_params->loop_filter_ref_deltas;
    state->SavedLoopFilterModeDeltas[i] =
        fh->loop_filter_params->loop_filter_mode_deltas;
    // save_segmentation_params( i )
    state->SavedFeatureEnabled[i] = fh->segmentation_params->FeatureEnabled;
    state->SavedFeatureData[i] = fh->segmentation_params->FeatureData;
  }
}

#ifdef FDUMP_DEFINE
void Av1FrameHeaderParser::FrameHeaderState::fdump(FILE* outfp,
                                                   int indent_level) const {
  fprintf(outfp, "frame_header {");
  indent_level = indent_level_incr(indent_level);

  bool has_temporal_point_info =
      (decoder_model_info_present_flag && !equal_picture_interval);

  if (!reduced_still_picture_header) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "show_existing_frame: %" PRIu32, show_existing_frame);

    if (show_existing_frame) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "frame_to_show_map_idx: %" PRIu32, frame_to_show_map_idx);
      if (has_temporal_point_info) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "frame_presentation_time: %" PRIu32,
                frame_presentation_time);
      }
      if (frame_id_numbers_present_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "display_frame_id: %" PRIu32, display_frame_id);
      }
      indent_level = indent_level_decr(indent_level);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "}");
      return;
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_type: %" PRIu32 " (%s)", frame_type,
            FrameTypeToString(frame_type).c_str());

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "show_frame: %" PRIu32, show_frame);

    if (show_frame && has_temporal_point_info) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "frame_presentation_time: %" PRIu32,
              frame_presentation_time);
    }

    if (!show_frame) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "showable_frame: %" PRIu32, showable_frame);
    }

    if (!(frame_type == SWITCH_FRAME ||
          (frame_type == KEY_FRAME && show_frame))) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "error_resilient_mode: %" PRIu32, error_resilient_mode);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "disable_cdf_update: %" PRIu32, disable_cdf_update);

  if (seq_force_screen_content_tools == kSelectScreenContentTools) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "allow_screen_content_tools: %" PRIu32,
            allow_screen_content_tools);
  }

  if (allow_screen_content_tools && seq_force_integer_mv == kSelectIntegerMv) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "force_integer_mv: %" PRIu32, force_integer_mv_coded);
  }

  if (frame_id_numbers_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "current_frame_id: %" PRIu32, current_frame_id);
  }

  if (frame_type != SWITCH_FRAME && !reduced_still_picture_header) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_size_override_flag: %" PRIu32,
            frame_size_override_flag);
  }

  if (OrderHintBits > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "order_hint: %" PRIu32, order_hint);
  }

  if (!(FrameIsIntra || error_resilient_mode)) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "primary_ref_frame: %" PRIu32, primary_ref_frame);
  }

  if (decoder_model_info_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "buffer_removal_time_present_flag: %" PRIu32,
            buffer_removal_time_present_flag);
    for (size_t i = 0; i < buffer_removal_time.size(); i++) {
      if (buffer_removal_time_coded[i]) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "buffer_removal_time[%zu]: %" PRIu32, i,
                buffer_removal_time[i]);
      }
    }
  }

  if (!(frame_type == SWITCH_FRAME ||
        (frame_type == KEY_FRAME && show_frame))) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "refresh_frame_flags: %" PRIu32, refresh_frame_flags);
  }

  if ((!FrameIsIntra || refresh_frame_flags != kAllFrames) &&
      error_resilient_mode && enable_order_hint) {
    fdump_uint32_array(outfp, indent_level, "ref_order_hint",
                       ref_order_hint.data(), ref_order_hint.size());
  }

  if (FrameIsIntra) {
    fdump_indent_level(outfp, indent_level);
    frame_size->fdump(outfp, indent_level);
    if (allow_screen_content_tools &&
        frame_size->UpscaledWidth == frame_size->FrameWidth) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "allow_intrabc: %" PRIu32, allow_intrabc);
    }
  } else {
    if (enable_order_hint) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "frame_refs_short_signaling: %" PRIu32,
              frame_refs_short_signaling);
      if (frame_refs_short_signaling) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "last_frame_idx: %" PRIu32, last_frame_idx);
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "gold_frame_idx: %" PRIu32, gold_frame_idx);
      }
    }
    if (!frame_refs_short_signaling) {
      fdump_uint32_array(outfp, indent_level, "ref_frame_idx",
                         ref_frame_idx.data(), ref_frame_idx.size());
    }
    if (frame_id_numbers_present_flag) {
      fdump_uint32_array(outfp, indent_level, "delta_frame_id_minus_1",
                         delta_frame_id_minus_1.data(),
                         delta_frame_id_minus_1.size());
    }
    fdump_indent_level(outfp, indent_level);
    frame_size->fdump(outfp, indent_level);
    if (!force_integer_mv) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "allow_high_precision_mv: %" PRIu32,
              allow_high_precision_mv);
    }
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "is_filter_switchable: %" PRIu32, is_filter_switchable);
    if (!is_filter_switchable) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "interpolation_filter: %" PRIu32, interpolation_filter);
    }
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "is_motion_mode_switchable: %" PRIu32,
            is_motion_mode_switchable);
    if (!(error_resilient_mode || !enable_ref_frame_mvs)) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "use_ref_frame_mvs: %" PRIu32, use_ref_frame_mvs);
    }
  }

  if (!(reduced_still_picture_header || disable_cdf_update)) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "disable_frame_end_update_cdf: %" PRIu32,
            disable_frame_end_update_cdf);
  }

  fdump_indent_level(outfp, indent_level);
  tile_info->fdump(outfp, indent_level);

  fdump_indent_level(outfp, indent_level);
  quantization_params->fdump(outfp, indent_level);

  fdump_indent_level(outfp, indent_level);
  segmentation_params->fdump(outfp, indent_level);

  if (quantization_params->base_q_idx > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "delta_q_present: %" PRIu32, delta_q_present);
  }
  if (delta_q_present) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "delta_q_res: %" PRIu32, delta_q_res);
    if (!allow_intrabc) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "delta_lf_present: %" PRIu32, delta_lf_present);
    }
    if (delta_lf_present) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "delta_lf_res: %" PRIu32, delta_lf_res);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "delta_lf_multi: %" PRIu32, delta_lf_multi);
    }
  }

  fdump_indent_level(outfp, indent_level);
  loop_filter_params->fdump(outfp, indent_level);

  fdump_indent_level(outfp, indent_level);
  cdef_params->fdump(outfp, indent_level);

  fdump_indent_level(outfp, indent_level);
  lr_params->fdump(outfp, indent_level);

  if (!CodedLossless) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "tx_mode_select: %" PRIu32, tx_mode_select);
  }

  if (!FrameIsIntra) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "reference_select: %" PRIu32, reference_select);
  }

  if (skipModeAllowed) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "skip_mode_present: %" PRIu32, skip_mode_present);
  }

  if (!(FrameIsIntra || error_resilient_mode || !enable_warped_motion)) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "allow_warped_motion: %" PRIu32, allow_warped_motion);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "reduced_tx_set: %" PRIu32, reduced_tx_set);

  if (!FrameIsIntra) {
    fdump_indent_level(outfp, indent_level);
    global_motion_params->fdump(outfp, indent_level);
  }

  if (film_grain_params != nullptr && film_grain_params->IsCoded()) {
    fdump_indent_level(outfp, indent_level);
    film_grain_params->fdump(outfp, indent_level);
  }

  // derived values
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "TxMode: %" PRIu32, TxMode);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "CodedLossless: %" PRIu32, CodedLossless);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "AllLossless: %" PRIu32, AllLossless);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
