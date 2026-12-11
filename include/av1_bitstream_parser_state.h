/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <memory>

#include "av1_sequence_header_parser.h"

namespace av1obu {

// The state that persists across OBUs in a bitstream: the active sequence
// header, needed to parse frame headers.
class Av1BitstreamParserState {
 public:
  Av1BitstreamParserState() = default;
  ~Av1BitstreamParserState() = default;
  // disable copy ctor, move ctor, and copy&move assignments
  Av1BitstreamParserState(const Av1BitstreamParserState&) = delete;
  Av1BitstreamParserState(Av1BitstreamParserState&&) = delete;
  Av1BitstreamParserState& operator=(const Av1BitstreamParserState&) = delete;
  Av1BitstreamParserState& operator=(Av1BitstreamParserState&&) = delete;

  // the last sequence header seen (nullptr if none)
  std::shared_ptr<struct Av1SequenceHeaderParser::SequenceHeaderState>
      sequence_header;
};

}  // namespace av1obu
