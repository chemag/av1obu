/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// av1_frame_size_parser_unittest.cc.
// Do not edit directly.

#include "av1_frame_size_parser.h"
#include <vector>
#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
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
  // sequence_header_obu payload (aomenc --superres-mode=1, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x7b, 0xb5,
      0xf7, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_size = Av1FrameSizeParser::ParseFrameSize(
      data, size, sequence_header.get(),
      /* frame_size_override_flag */ 0);
  }
  {
  // sequence_header_obu payload (aomenc --resize-mode=1, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf3, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_size = Av1FrameSizeParser::ParseFrameSize(
      data, size, sequence_header.get(),
      /* frame_size_override_flag */ 1);
  }
  {
  // sequence_header_obu payload (aomenc --resize-mode=1, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf3, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  // the previous frame (117x96, rendered at 176x144) went into slot 1
  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.RefValid[0] = 1;
  bitstream_parser_state.RefUpscaledWidth[0] = 176;
  bitstream_parser_state.RefFrameHeight[0] = 144;
  bitstream_parser_state.RefRenderWidth[0] = 176;
  bitstream_parser_state.RefRenderHeight[0] = 144;
  bitstream_parser_state.RefValid[1] = 1;
  bitstream_parser_state.RefUpscaledWidth[1] = 117;
  bitstream_parser_state.RefFrameHeight[1] = 96;
  bitstream_parser_state.RefRenderWidth[1] = 176;
  bitstream_parser_state.RefRenderHeight[1] = 144;
  const std::vector<uint32_t> ref_frame_idx = {0, 0, 0, 0, 1, 0, 0};
  auto frame_size = Av1FrameSizeParser::ParseFrameSizeWithRefs(
      data, size, sequence_header.get(),
      /* frame_size_override_flag */ 1, ref_frame_idx, &bitstream_parser_state);
  }
  return 0;
}
