/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

// A class for parsing out a decoder model info (`decoder_model_info()`, as
// defined in Section 5.5.4 of the AV1 spec).
class Av1DecoderModelInfoParser {
 public:
  // The parsed state of the decoder model info.
  struct DecoderModelInfoState {
    DecoderModelInfoState() = default;
    ~DecoderModelInfoState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    DecoderModelInfoState(const DecoderModelInfoState&) = delete;
    DecoderModelInfoState(DecoderModelInfoState&&) = delete;
    DecoderModelInfoState& operator=(const DecoderModelInfoState&) = delete;
    DecoderModelInfoState& operator=(DecoderModelInfoState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t buffer_delay_length_minus_1 = 0;
    uint32_t num_units_in_decoding_tick = 0;
    uint32_t buffer_removal_time_length_minus_1 = 0;
    uint32_t frame_presentation_time_length_minus_1 = 0;
  };

  // Parse the decoder model info from the supplied buffer.
  static std::unique_ptr<DecoderModelInfoState> ParseDecoderModelInfo(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<DecoderModelInfoState> ParseDecoderModelInfo(
      BitBuffer* bit_buffer) noexcept;
};

}  // namespace av1obu
