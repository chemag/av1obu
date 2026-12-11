/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "av1_common.h"
#include "av1_sequence_header_parser.h"
#include "rtc_common.h"

namespace av1obu {

// A class for parsing out the start of a frame header OBU
// (`frame_header_obu()` -> `uncompressed_header()`, as defined in Section
// 5.9.2 of the AV1 spec).
//
// The parser stops after `primary_ref_frame`: that covers the frame type,
// the show/showable flags, the presentation time, the frame id, and the
// order hint, which is what a container-level analysis needs. The rest of
// the header (frame size, reference frames, quantization, segmentation,
// loop filter, tile info...) needs the full reference frame state, and is
// not parsed (yet).
class Av1FrameHeaderParser {
 public:
  // The parsed state of the frame header.
  struct FrameHeaderState {
    FrameHeaderState() = default;
    ~FrameHeaderState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    FrameHeaderState(const FrameHeaderState&) = delete;
    FrameHeaderState(FrameHeaderState&&) = delete;
    FrameHeaderState& operator=(const FrameHeaderState&) = delete;
    FrameHeaderState& operator=(FrameHeaderState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters (copied from the active sequence header)
    uint32_t reduced_still_picture_header = 0;
    uint32_t decoder_model_info_present_flag = 0;
    uint32_t equal_picture_interval = 0;
    uint32_t frame_id_numbers_present_flag = 0;

    // contents
    uint32_t show_existing_frame = 0;
    uint32_t frame_to_show_map_idx = 0;
    // temporal_point_info() (Section 5.9.31)
    uint32_t frame_presentation_time = 0;
    uint32_t display_frame_id = 0;
    uint32_t frame_type = KEY_FRAME;
    uint32_t show_frame = 0;
    uint32_t showable_frame = 0;
    uint32_t error_resilient_mode = 0;
    uint32_t disable_cdf_update = 0;
    uint32_t allow_screen_content_tools = 0;
    uint32_t force_integer_mv = 0;
    uint32_t current_frame_id = 0;
    uint32_t frame_size_override_flag = 0;
    uint32_t order_hint = 0;
    uint32_t primary_ref_frame = kPrimaryRefNone;

    // derived values
    uint32_t FrameIsIntra = 0;

    // helper functions
    // true if the frame type is known: a show_existing_frame header
    // carries no frame_type (it is the type of the frame being shown)
    bool IsFrameTypeKnown() const noexcept { return !show_existing_frame; }
  };

  // Parse the frame header from the supplied buffer. Needs the active
  // sequence header.
  static std::unique_ptr<FrameHeaderState> ParseFrameHeader(
      const uint8_t* data, size_t length,
      const Av1SequenceHeaderParser::SequenceHeaderState*
          sequence_header) noexcept;
  static std::unique_ptr<FrameHeaderState> ParseFrameHeader(
      BitBuffer* bit_buffer, const Av1SequenceHeaderParser::SequenceHeaderState*
                                 sequence_header) noexcept;
};

}  // namespace av1obu
