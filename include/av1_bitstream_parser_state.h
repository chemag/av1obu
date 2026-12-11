/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_common.h"
#include "av1_film_grain_params_parser.h"
#include "av1_frame_header_parser.h"
#include "av1_sequence_header_parser.h"

namespace av1obu {

// The state that persists across OBUs in a bitstream: the active sequence
// header, needed to parse frame headers, and the reference frame state
// that frame header parsing depends on.
class Av1BitstreamParserState {
 public:
  Av1BitstreamParserState() {
    // never-written slots load the setup_past_independence() values
    SavedGmParams.fill(GetDefaultGmParams());
    SavedLoopFilterRefDeltas.fill(GetDefaultLoopFilterRefDeltas());
  }
  ~Av1BitstreamParserState() = default;
  // disable copy ctor, move ctor, and copy&move assignments
  Av1BitstreamParserState(const Av1BitstreamParserState&) = delete;
  Av1BitstreamParserState(Av1BitstreamParserState&&) = delete;
  Av1BitstreamParserState& operator=(const Av1BitstreamParserState&) = delete;
  Av1BitstreamParserState& operator=(Av1BitstreamParserState&&) = delete;

  // the last sequence header seen (nullptr if none)
  std::shared_ptr<struct Av1SequenceHeaderParser::SequenceHeaderState>
      sequence_header;

  // Reference frame state, one entry per reference slot (Section 7.20,
  // "Reference frame update process", restricted to the values that header
  // parsing needs: no frame store, motion vectors, segment ids, or CDFs).
  std::array<uint32_t, kNumRefFrames> RefValid = {};
  std::array<uint32_t, kNumRefFrames> RefFrameId = {};
  std::array<uint32_t, kNumRefFrames> RefFrameType = {};
  std::array<uint32_t, kNumRefFrames> RefOrderHint = {};
  std::array<uint32_t, kNumRefFrames> RefUpscaledWidth = {};
  std::array<uint32_t, kNumRefFrames> RefFrameWidth = {};
  std::array<uint32_t, kNumRefFrames> RefFrameHeight = {};
  std::array<uint32_t, kNumRefFrames> RefRenderWidth = {};
  std::array<uint32_t, kNumRefFrames> RefRenderHeight = {};
  std::array<uint32_t, kNumRefFrames> RefMiCols = {};
  std::array<uint32_t, kNumRefFrames> RefMiRows = {};
  // OrderHints[LAST_FRAME..ALTREF_FRAME] of the last frame (Section
  // 5.9.2): an intra-only frame keeps (and saves) the previous values
  std::array<uint32_t, kTotalRefsPerFrame> OrderHints = {};
  // SavedOrderHints[i][LAST_FRAME..ALTREF_FRAME]
  std::array<std::array<uint32_t, kTotalRefsPerFrame>, kNumRefFrames>
      SavedOrderHints = {};
  // save_loop_filter_params(), save_segmentation_params(), and
  // SavedGmParams (Section 7.20)
  std::array<GmParamsArray, kNumRefFrames> SavedGmParams;
  std::array<LoopFilterRefDeltasArray, kNumRefFrames> SavedLoopFilterRefDeltas;
  std::array<LoopFilterModeDeltasArray, kNumRefFrames>
      SavedLoopFilterModeDeltas = {};
  std::array<SegmentationFeatureArray, kNumRefFrames> SavedFeatureEnabled = {};
  std::array<SegmentationFeatureArray, kNumRefFrames> SavedFeatureData = {};
  // save_grain_params() (Section 7.20): the film grain params of the frame
  // in each slot (nullptr for an empty slot)
  std::array<std::shared_ptr<Av1FilmGrainParamsParser::FilmGrainParamsState>,
             kNumRefFrames>
      RefGrainParams;

  // frame header OBU state (Section 5.9.1, "General frame header OBU
  // syntax"): SeenFrameHeader is 1 between a frame header and the last
  // tile group of its frame, when a frame header OBU is a copy
  // (frame_header_copy()) of the last one
  uint32_t SeenFrameHeader = 0;
  // the last frame header, and its bytes (header_size_bits bits)
  std::shared_ptr<struct Av1FrameHeaderParser::FrameHeaderState> frame_header;
  std::vector<uint8_t> frame_header_bytes;
  // the next tile of the frame (Section 5.11.1)
  uint32_t TileNum = 0;
};

}  // namespace av1obu
