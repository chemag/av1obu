/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_obu_parser.h"
#include "rtc_common.h"

namespace av1obu {

// A class for parsing out an AV1 codec configuration record
// (`AV1CodecConfigurationRecord`, the contents of the ISOBMFF `av1C` box,
// as defined in Section 2.3.3 of the "AV1 Codec ISO Media File Format
// Binding" spec). The input is the box payload, without the box header
// (size and type). The configOBUs are parsed as a low-overhead bitstream,
// and the sequence header they carry is stored in the bitstream parser
// state.
class Av1ConfigurationBoxParser {
 public:
  // The parsed state of the av1C.
  struct ConfigurationBoxState {
    ConfigurationBoxState() = default;
    ~ConfigurationBoxState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ConfigurationBoxState(const ConfigurationBoxState&) = delete;
    ConfigurationBoxState(ConfigurationBoxState&&) = delete;
    ConfigurationBoxState& operator=(const ConfigurationBoxState&) = delete;
    ConfigurationBoxState& operator=(ConfigurationBoxState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t marker = 0;
    uint32_t version = 0;
    uint32_t seq_profile = 0;
    uint32_t seq_level_idx_0 = 0;
    uint32_t seq_tier_0 = 0;
    uint32_t high_bitdepth = 0;
    uint32_t twelve_bit = 0;
    uint32_t monochrome = 0;
    uint32_t chroma_subsampling_x = 0;
    uint32_t chroma_subsampling_y = 0;
    uint32_t chroma_sample_position = 0;
    uint32_t reserved = 0;
    uint32_t initial_presentation_delay_present = 0;
    uint32_t initial_presentation_delay_minus_one = 0;
    // configOBUs (zero or more OBUs, normally a sequence header and
    // optionally metadata OBUs)
    std::vector<std::unique_ptr<struct Av1ObuParser::ObuState>> config_obus;
  };

  // Parse the av1C payload from the supplied buffer.
  static std::unique_ptr<ConfigurationBoxState> ParseConfigurationBox(
      const uint8_t* data, size_t length,
      Av1BitstreamParserState* bitstream_parser_state,
      ParsingOptions parsing_options) noexcept;
};

}  // namespace av1obu
