/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_frame_header_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_common.h"
#include "av1_sequence_header_parser.h"

namespace av1obu {

// Parse the frame header from the supplied buffer.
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
  // Section 7.5: "It is a requirement of bitstream conformance that a
  // sequence header OBU has been received before a frame header OBU."
  if (sequence_header == nullptr) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: frame header without a sequence header\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // AV1 uncompressed_header() parser.
  // Section 5.9.2 ("Uncompressed header syntax") of the AV1 spec.
  auto frame_header = std::make_unique<FrameHeaderState>();

  // input parameters
  frame_header->reduced_still_picture_header =
      sequence_header->reduced_still_picture_header;
  frame_header->decoder_model_info_present_flag =
      sequence_header->decoder_model_info_present_flag;
  frame_header->equal_picture_interval =
      (sequence_header->timing_info != nullptr)
          ? sequence_header->timing_info->equal_picture_interval
          : 0;
  frame_header->frame_id_numbers_present_flag =
      sequence_header->frame_id_numbers_present_flag;

  uint32_t id_len = 0;
  if (sequence_header->frame_id_numbers_present_flag) {
    id_len = sequence_header->additional_frame_id_length_minus_1 +
             sequence_header->delta_frame_id_length_minus_2 + 3;
  }
  // temporal_point_info() length
  size_t frame_presentation_time_length = 0;
  if (sequence_header->decoder_model_info != nullptr) {
    frame_presentation_time_length =
        sequence_header->decoder_model_info
            ->frame_presentation_time_length_minus_1 +
        1;
  }
  bool has_temporal_point_info =
      (frame_header->decoder_model_info_present_flag &&
       !frame_header->equal_picture_interval);

  if (sequence_header->reduced_still_picture_header) {
    frame_header->show_existing_frame = 0;
    frame_header->frame_type = KEY_FRAME;
    frame_header->FrameIsIntra = 1;
    frame_header->show_frame = 1;
    frame_header->showable_frame = 0;

  } else {
    // show_existing_frame  f(1)
    if (!bit_buffer->ReadBits(1, frame_header->show_existing_frame)) {
      return nullptr;
    }

    if (frame_header->show_existing_frame) {
      // frame_to_show_map_idx  f(3)
      if (!bit_buffer->ReadBits(3, frame_header->frame_to_show_map_idx)) {
        return nullptr;
      }
      if (has_temporal_point_info) {
        // temporal_point_info()
        // frame_presentation_time  f(n)
        if (!bit_buffer->ReadBits(frame_presentation_time_length,
                                  frame_header->frame_presentation_time)) {
          return nullptr;
        }
      }
      if (sequence_header->frame_id_numbers_present_flag) {
        // display_frame_id  f(idLen)
        if (!bit_buffer->ReadBits(id_len, frame_header->display_frame_id)) {
          return nullptr;
        }
      }
      // frame_type = RefFrameType[frame_to_show_map_idx]: needs the
      // reference frame state, which we do not keep
      return frame_header;
    }

    // frame_type  f(2)
    if (!bit_buffer->ReadBits(2, frame_header->frame_type)) {
      return nullptr;
    }
    frame_header->FrameIsIntra =
        (frame_header->frame_type == INTRA_ONLY_FRAME ||
         frame_header->frame_type == KEY_FRAME)
            ? 1
            : 0;

    // show_frame  f(1)
    if (!bit_buffer->ReadBits(1, frame_header->show_frame)) {
      return nullptr;
    }

    if (frame_header->show_frame && has_temporal_point_info) {
      // temporal_point_info()
      // frame_presentation_time  f(n)
      if (!bit_buffer->ReadBits(frame_presentation_time_length,
                                frame_header->frame_presentation_time)) {
        return nullptr;
      }
    }

    if (frame_header->show_frame) {
      frame_header->showable_frame =
          (frame_header->frame_type != KEY_FRAME) ? 1 : 0;
    } else {
      // showable_frame  f(1)
      if (!bit_buffer->ReadBits(1, frame_header->showable_frame)) {
        return nullptr;
      }
    }

    if (frame_header->frame_type == SWITCH_FRAME ||
        (frame_header->frame_type == KEY_FRAME && frame_header->show_frame)) {
      frame_header->error_resilient_mode = 1;
    } else {
      // error_resilient_mode  f(1)
      if (!bit_buffer->ReadBits(1, frame_header->error_resilient_mode)) {
        return nullptr;
      }
    }
  }

  // disable_cdf_update  f(1)
  if (!bit_buffer->ReadBits(1, frame_header->disable_cdf_update)) {
    return nullptr;
  }

  if (sequence_header->seq_force_screen_content_tools ==
      kSelectScreenContentTools) {
    // allow_screen_content_tools  f(1)
    if (!bit_buffer->ReadBits(1, frame_header->allow_screen_content_tools)) {
      return nullptr;
    }
  } else {
    frame_header->allow_screen_content_tools =
        sequence_header->seq_force_screen_content_tools;
  }

  if (frame_header->allow_screen_content_tools) {
    if (sequence_header->seq_force_integer_mv == kSelectIntegerMv) {
      // force_integer_mv  f(1)
      if (!bit_buffer->ReadBits(1, frame_header->force_integer_mv)) {
        return nullptr;
      }
    } else {
      frame_header->force_integer_mv = sequence_header->seq_force_integer_mv;
    }
  } else {
    frame_header->force_integer_mv = 0;
  }
  if (frame_header->FrameIsIntra) {
    frame_header->force_integer_mv = 1;
  }

  if (sequence_header->frame_id_numbers_present_flag) {
    // current_frame_id  f(idLen)
    if (!bit_buffer->ReadBits(id_len, frame_header->current_frame_id)) {
      return nullptr;
    }
  } else {
    frame_header->current_frame_id = 0;
  }

  if (frame_header->frame_type == SWITCH_FRAME) {
    frame_header->frame_size_override_flag = 1;
  } else if (sequence_header->reduced_still_picture_header) {
    frame_header->frame_size_override_flag = 0;
  } else {
    // frame_size_override_flag  f(1)
    if (!bit_buffer->ReadBits(1, frame_header->frame_size_override_flag)) {
      return nullptr;
    }
  }

  if (sequence_header->OrderHintBits > 0) {
    // order_hint  f(OrderHintBits)
    if (!bit_buffer->ReadBits(sequence_header->OrderHintBits,
                              frame_header->order_hint)) {
      return nullptr;
    }
  } else {
    frame_header->order_hint = 0;
  }

  if (frame_header->FrameIsIntra || frame_header->error_resilient_mode) {
    frame_header->primary_ref_frame = kPrimaryRefNone;
  } else {
    // primary_ref_frame  f(3)
    if (!bit_buffer->ReadBits(3, frame_header->primary_ref_frame)) {
      return nullptr;
    }
  }

  // the rest of uncompressed_header() is not parsed (yet)
  return frame_header;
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

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "showable_frame: %" PRIu32, showable_frame);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "error_resilient_mode: %" PRIu32, error_resilient_mode);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "disable_cdf_update: %" PRIu32, disable_cdf_update);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "allow_screen_content_tools: %" PRIu32,
          allow_screen_content_tools);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "force_integer_mv: %" PRIu32, force_integer_mv);

  if (frame_id_numbers_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "current_frame_id: %" PRIu32, current_frame_id);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frame_size_override_flag: %" PRIu32,
          frame_size_override_flag);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "order_hint: %" PRIu32, order_hint);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "primary_ref_frame: %" PRIu32, primary_ref_frame);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
