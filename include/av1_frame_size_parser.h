/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "av1_common.h"
#include "av1_sequence_header_parser.h"
#include "rtc_common.h"

namespace av1obu {

class Av1BitstreamParserState;

// A class for parsing out the frame size of a frame header: `frame_size()`
// (Section 5.9.5 of the AV1 spec), `superres_params()` (Section 5.9.8),
// `compute_image_size()` (Section 5.9.9), and `render_size()` (Section
// 5.9.6), or, for inter frames that can copy the size of a reference
// frame, `frame_size_with_refs()` (Section 5.9.7).
class Av1FrameSizeParser {
 public:
  // The parsed state of the frame size.
  struct FrameSizeState {
    FrameSizeState() = default;
    ~FrameSizeState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    FrameSizeState(const FrameSizeState&) = delete;
    FrameSizeState(FrameSizeState&&) = delete;
    FrameSizeState& operator=(const FrameSizeState&) = delete;
    FrameSizeState& operator=(FrameSizeState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t frame_size_override_flag = 0;
    uint32_t enable_superres = 0;
    // true if parsed as frame_size_with_refs()
    bool with_refs = false;

    // contents
    // frame_size_with_refs(): found_ref[i] for each reference read (the
    // loop stops at the first found_ref equal to 1)
    std::vector<uint32_t> found_ref;
    // frame_size()
    uint32_t frame_width_minus_1 = 0;
    uint32_t frame_height_minus_1 = 0;
    // superres_params()
    uint32_t use_superres = 0;
    uint32_t coded_denom = 0;
    // render_size()
    uint32_t render_and_frame_size_different = 0;
    uint32_t render_width_minus_1 = 0;
    uint32_t render_height_minus_1 = 0;

    // derived values
    uint32_t UpscaledWidth = 0;
    uint32_t FrameWidth = 0;
    uint32_t FrameHeight = 0;
    uint32_t SuperresDenom = kSuperresNum;
    uint32_t MiCols = 0;
    uint32_t MiRows = 0;
    uint32_t RenderWidth = 0;
    uint32_t RenderHeight = 0;

    // helper functions
    // true if the size was copied from a reference frame
    bool IsFoundRef() const noexcept {
      return !found_ref.empty() && found_ref.back() == 1;
    }
  };

  // Parse frame_size() and render_size() from the supplied buffer.
  static std::unique_ptr<FrameSizeState> ParseFrameSize(
      const uint8_t* data, size_t length,
      const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
      uint32_t frame_size_override_flag) noexcept;
  static std::unique_ptr<FrameSizeState> ParseFrameSize(
      BitBuffer* bit_buffer,
      const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
      uint32_t frame_size_override_flag) noexcept;

  // Parse frame_size_with_refs() from the supplied buffer. The reference
  // frame sizes come from the bitstream parser state, indexed by
  // ref_frame_idx[].
  static std::unique_ptr<FrameSizeState> ParseFrameSizeWithRefs(
      const uint8_t* data, size_t length,
      const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
      uint32_t frame_size_override_flag,
      const std::vector<uint32_t>& ref_frame_idx,
      const Av1BitstreamParserState* bitstream_parser_state) noexcept;
  static std::unique_ptr<FrameSizeState> ParseFrameSizeWithRefs(
      BitBuffer* bit_buffer,
      const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
      uint32_t frame_size_override_flag,
      const std::vector<uint32_t>& ref_frame_idx,
      const Av1BitstreamParserState* bitstream_parser_state) noexcept;

 private:
  // frame_size() without render_size()
  static bool ParseFrameSizeOnly(
      BitBuffer* bit_buffer,
      const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
      FrameSizeState* frame_size) noexcept;
  static bool ParseSuperresParams(BitBuffer* bit_buffer,
                                  FrameSizeState* frame_size) noexcept;
  static void ComputeImageSize(FrameSizeState* frame_size) noexcept;
  static bool ParseRenderSize(BitBuffer* bit_buffer,
                              FrameSizeState* frame_size) noexcept;
};

}  // namespace av1obu
