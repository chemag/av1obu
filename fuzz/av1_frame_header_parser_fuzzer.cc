/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// av1_frame_header_parser_unittest.cc.
// Do not edit directly.

#include "av1_frame_header_parser.h"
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
  // sequence_header_obu payload (libaom, 176x144, 8-bit 4:2:0, BT.709)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x00, 0x00, 0x00, 0x03, 0xbd, 0x7c, 0x79, 0xb5,
      0xf2, 0x20, 0x20, 0x20, 0x20, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      data, size, sequence_header.get());
  }
  {
  // sequence_header_obu payload (aomenc --timing-info=model, 176x144)
  const uint8_t sequence_header_buffer[] = {
      // clang-format off
      0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
      0x79, 0x78, 0x00, 0x00, 0x00, 0x0a, 0x53, 0x00,
      0x00, 0x03, 0x5f, 0x91, 0x5f, 0x90, 0xbb, 0xbd,
      0x7c, 0x79, 0xb5, 0xf3, 0x00, 0x80
      // clang-format on
  };
  auto sequence_header = Av1SequenceHeaderParser::ParseSequenceHeader(
      sequence_header_buffer, sizeof(sequence_header_buffer));
  auto frame_header = Av1FrameHeaderParser::ParseFrameHeader(
      data, size, sequence_header.get());
  }
  return 0;
}
