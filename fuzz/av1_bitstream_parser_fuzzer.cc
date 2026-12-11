/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// av1_bitstream_parser_unittest.cc.
// Do not edit directly.

#include "av1_bitstream_parser.h"
#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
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
  ParsingOptions parsing_options;
  auto bitstream = Av1BitstreamParser::ParseBitstream(data, size,
                                                      parsing_options);
  }
  {
  ParsingOptions parsing_options;
  auto ivf_bitstream = Av1BitstreamParser::ParseIvfBitstream(
      data, size, parsing_options);
  }
  return 0;
}
