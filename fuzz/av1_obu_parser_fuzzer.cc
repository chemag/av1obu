/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// av1_obu_parser_unittest.cc.
// Do not edit directly.

#include "av1_obu_parser.h"
#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_frame_header_parser.h"
#include "av1_sequence_header_parser.h"
#include "rtc_common.h"


// libfuzzer infra to test the fuzz target
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  // the code below is copied verbatim out of a unit test, where it sits
  // inside "namespace av1obu", and so refers to the project's types
  // unqualified. This entry point cannot: it has to be extern "C" at
  // global scope. Pull the namespace in rather than qualifying each name,
  // which would mean keeping a list of them here.
  using namespace av1obu;  // NOLINT(build/namespaces)
  // a test with no fuzzer::conv markers converts to an empty body
  (void)data;
  (void)size;
  {
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  auto obu = Av1ObuParser::ParseObu(data, size,
                                    &bitstream_parser_state, parsing_options);
  }
  {
  // sequence_header_obu payload (aomenc --error-resilient=1, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x7f, 0x03,
      0x6b, 0xe6, 0x01
      // clang-format on
  };
  // the uncompressed_header() of the key frame (first temporal unit)
  const uint8_t key_frame_buffer[] = {
      // clang-format off
      0x14, 0x40, 0x40, 0x00, 0x68, 0xda, 0x81, 0x85,
      0x96, 0x52, 0x62, 0x5b, 0x82, 0x0a, 0xc0, 0x28
      // clang-format on
  };
  // the frame header OBU (OBU_FRAME_HEADER) that the copy repeats
  const uint8_t frame_header_buffer[] = {
      // clang-format off
      0x1a, 0x27, 0x25, 0x10, 0x11, 0x04, 0x02, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0xa3, 0x8a,
      0x01, 0xb6, 0xc6, 0x5c, 0x51, 0x75, 0x80, 0x40,
      0x10
      // clang-format on
  };
  Av1BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  bitstream_parser_state.sequence_header =
      Av1SequenceHeaderParser::ParseSequenceHeader(
          sequence_header_buffer, sizeof(sequence_header_buffer));
  auto key_frame = Av1FrameHeaderParser::ParseFrameHeader(
      key_frame_buffer, sizeof(key_frame_buffer), &bitstream_parser_state, 0,
      0);
  auto frame_header_obu =
      Av1ObuParser::ParseObu(frame_header_buffer, sizeof(frame_header_buffer),
                             &bitstream_parser_state, parsing_options);
  auto obu = Av1ObuParser::ParseObu(data, size,
                                    &bitstream_parser_state, parsing_options);
  }
  return 0;
}
