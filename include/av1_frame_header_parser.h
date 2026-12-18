/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <array>
#include <memory>
#include <vector>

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
#include "rtc_common.h"

namespace av1obu {

class Av1BitstreamParserState;

// A class for parsing out a frame header (`frame_header_obu()` ->
// `uncompressed_header()`, as defined in Section 5.9.2 of the AV1 spec).
//
// The parser reads the whole uncompressed header. It needs the reference
// frame state of the bitstream (the sizes, order hints, and saved
// parameters of the frames in each reference slot), and updates it after
// the header, as the reference frame update process does (Section 7.20,
// restricted to the header-level state). Sub-structures have their own
// parsers (frame size, tile info, quantization, segmentation, loop filter,
// CDEF, loop restoration, global motion, and film grain params).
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

    // input parameters (copied from the active sequence header, and from
    // the OBU extension header)
    uint32_t reduced_still_picture_header = 0;
    uint32_t decoder_model_info_present_flag = 0;
    uint32_t equal_picture_interval = 0;
    uint32_t frame_id_numbers_present_flag = 0;
    uint32_t seq_force_screen_content_tools = kSelectScreenContentTools;
    uint32_t seq_force_integer_mv = kSelectIntegerMv;
    uint32_t enable_order_hint = 0;
    uint32_t OrderHintBits = 0;
    uint32_t enable_ref_frame_mvs = 0;
    uint32_t enable_warped_motion = 0;
    uint32_t film_grain_params_present = 0;
    uint32_t temporal_id = 0;
    uint32_t spatial_id = 0;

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
    // force_integer_mv after the "if ( FrameIsIntra ) force_integer_mv =
    // 1" of the syntax (force_integer_mv_coded has the coded bit)
    uint32_t force_integer_mv = 0;
    uint32_t force_integer_mv_coded = 0;
    uint32_t current_frame_id = 0;
    uint32_t frame_size_override_flag = 0;
    uint32_t order_hint = 0;
    uint32_t primary_ref_frame = kPrimaryRefNone;
    uint32_t buffer_removal_time_present_flag = 0;
    // buffer_removal_time[opNum], for each operating point (only valid
    // where buffer_removal_time_coded[opNum] is 1)
    std::vector<uint32_t> buffer_removal_time;
    std::vector<uint32_t> buffer_removal_time_coded;
    uint32_t refresh_frame_flags = 0;
    std::array<uint32_t, kNumRefFrames> ref_order_hint = {};
    // frame_size() + render_size(), or frame_size_with_refs()
    std::unique_ptr<struct Av1FrameSizeParser::FrameSizeState> frame_size;
    uint32_t allow_intrabc = 0;
    uint32_t frame_refs_short_signaling = 0;
    uint32_t last_frame_idx = 0;
    uint32_t gold_frame_idx = 0;
    // ref_frame_idx[i] for i = 0..REFS_PER_FRAME-1 (coded, or derived by
    // set_frame_refs() when frame_refs_short_signaling is 1)
    std::vector<uint32_t> ref_frame_idx;
    std::vector<uint32_t> delta_frame_id_minus_1;
    uint32_t allow_high_precision_mv = 0;
    // read_interpolation_filter() (Section 5.9.10)
    uint32_t is_filter_switchable = 0;
    uint32_t interpolation_filter = EIGHTTAP;
    uint32_t is_motion_mode_switchable = 0;
    uint32_t use_ref_frame_mvs = 0;
    uint32_t disable_frame_end_update_cdf = 0;
    std::unique_ptr<struct Av1TileInfoParser::TileInfoState> tile_info;
    std::unique_ptr<struct Av1QuantizationParamsParser::QuantizationParamsState>
        quantization_params;
    std::unique_ptr<struct Av1SegmentationParamsParser::SegmentationParamsState>
        segmentation_params;
    // delta_q_params() (Section 5.9.17)
    uint32_t delta_q_present = 0;
    uint32_t delta_q_res = 0;
    // delta_lf_params() (Section 5.9.18)
    uint32_t delta_lf_present = 0;
    uint32_t delta_lf_res = 0;
    uint32_t delta_lf_multi = 0;
    std::unique_ptr<struct Av1LoopFilterParamsParser::LoopFilterParamsState>
        loop_filter_params;
    std::unique_ptr<struct Av1CdefParamsParser::CdefParamsState> cdef_params;
    std::unique_ptr<struct Av1LrParamsParser::LrParamsState> lr_params;
    // read_tx_mode() (Section 5.9.21)
    uint32_t tx_mode_select = 0;
    // frame_reference_mode() (Section 5.9.23)
    uint32_t reference_select = 0;
    // skip_mode_params() (Section 5.9.22)
    uint32_t skip_mode_present = 0;
    uint32_t allow_warped_motion = 0;
    uint32_t reduced_tx_set = 0;
    std::unique_ptr<struct Av1GlobalMotionParamsParser::GlobalMotionParamsState>
        global_motion_params;
    // film_grain_params() (shared with the reference slots it is saved
    // into, and loaded from by a show_existing_frame header)
    std::shared_ptr<struct Av1FilmGrainParamsParser::FilmGrainParamsState>
        film_grain_params;

    // derived values
    uint32_t FrameIsIntra = 0;
    uint32_t OrderHint = 0;
    // for a show_existing_frame header, true if the frame to show is a
    // valid reference frame (so frame_type and the frame size are known)
    bool show_existing_frame_ref_valid = false;
    // OrderHints[ref] and RefFrameSignBias[ref], for ref = LAST_FRAME..
    // ALTREF_FRAME (entry 0 unused)
    std::array<uint32_t, kTotalRefsPerFrame> OrderHints = {};
    std::array<uint32_t, kTotalRefsPerFrame> RefFrameSignBias = {};
    std::vector<uint32_t> expectedFrameId;
    // the frame size (from frame_size, or from the frame to show)
    uint32_t UpscaledWidth = 0;
    uint32_t FrameWidth = 0;
    uint32_t FrameHeight = 0;
    uint32_t RenderWidth = 0;
    uint32_t RenderHeight = 0;
    uint32_t MiCols = 0;
    uint32_t MiRows = 0;
    uint32_t CodedLossless = 0;
    uint32_t AllLossless = 0;
    std::array<uint32_t, kMaxSegments> LosslessArray = {};
    uint32_t TxMode = ONLY_4X4;
    uint32_t skipModeAllowed = 0;
    std::array<uint32_t, 2> SkipModeFrame = {};
    // size of the uncompressed_header(), in bits (the frame_header_copy()
    // of a redundant frame header is this long)
    size_t header_size_bits = 0;

    // helper functions
    // true if the frame type is known: a show_existing_frame header
    // carries no frame_type (it is the type of the frame being shown,
    // which needs that frame to be in the reference frame state)
    bool IsFrameTypeKnown() const noexcept {
      return !show_existing_frame || show_existing_frame_ref_valid;
    }
  };

  // Parse the frame header from the supplied buffer, with a fresh
  // bitstream parser state (no reference frames). Needs the active
  // sequence header.
  static std::unique_ptr<FrameHeaderState> ParseFrameHeader(
      const uint8_t* data, size_t length,
      const Av1SequenceHeaderParser::SequenceHeaderState*
          sequence_header) noexcept;
  static std::unique_ptr<FrameHeaderState> ParseFrameHeader(
      BitBuffer* bit_buffer, const Av1SequenceHeaderParser::SequenceHeaderState*
                                 sequence_header) noexcept;

  // Parse the frame header from the supplied buffer, using (and updating)
  // the bitstream parser state, which must hold the active sequence
  // header. temporal_id and spatial_id come from the OBU extension header
  // (0 if there is none).
  static std::unique_ptr<FrameHeaderState> ParseFrameHeader(
      const uint8_t* data, size_t length,
      Av1BitstreamParserState* bitstream_parser_state, uint32_t temporal_id,
      uint32_t spatial_id) noexcept;
  static std::unique_ptr<FrameHeaderState> ParseFrameHeader(
      BitBuffer* bit_buffer, Av1BitstreamParserState* bitstream_parser_state,
      uint32_t temporal_id, uint32_t spatial_id) noexcept;

  // get_relative_dist() (Section 5.9.3): the signed distance from order
  // hint b to order hint a, in [-(1 << (OrderHintBits - 1)),
  // (1 << (OrderHintBits - 1)) - 1]. 0 when enable_order_hint is 0.
  // order_hint_bits is OrderHintBits (at most 8).
  static int32_t GetRelativeDist(uint32_t enable_order_hint,
                                 uint32_t order_hint_bits, uint32_t a,
                                 uint32_t b) noexcept;

 private:
  static std::unique_ptr<FrameHeaderState> ParseFrameHeaderInternal(
      BitBuffer* bit_buffer,
      const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
      Av1BitstreamParserState* bitstream_parser_state, uint32_t temporal_id,
      uint32_t spatial_id) noexcept;
  // set_frame_refs() (Section 7.8)
  static void SetFrameRefs(
      FrameHeaderState* frame_header,
      const Av1BitstreamParserState* bitstream_parser_state) noexcept;
  // skip_mode_params() (Section 5.9.22)
  static bool ParseSkipModeParams(
      BitBuffer* bit_buffer, FrameHeaderState* frame_header,
      const Av1BitstreamParserState* bitstream_parser_state) noexcept;
  // reference frame update process (Section 7.20)
  static void UpdateReferenceFrames(
      const FrameHeaderState* frame_header,
      const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
      Av1BitstreamParserState* bitstream_parser_state) noexcept;
};

}  // namespace av1obu
