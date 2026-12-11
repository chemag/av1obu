/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// av1_lr_params_parser_unittest.cc.
// Do not edit directly.

#include "av1_lr_params_parser.h"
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
  auto lr_params = Av1LrParamsParser::ParseLrParams(
      data, size, /* NumPlanes */ 3, /* AllLossless */ 0,
      /* allow_intrabc */ 0, /* enable_restoration */ 1,
      /* use_128x128_superblock */ 1, /* subsampling_x */ 1,
      /* subsampling_y */ 1);
  }
  {
  auto lr_params = Av1LrParamsParser::ParseLrParams(
      data, size, /* NumPlanes */ 3, /* AllLossless */ 0,
      /* allow_intrabc */ 0, /* enable_restoration */ 1,
      /* use_128x128_superblock */ 0, /* subsampling_x */ 1,
      /* subsampling_y */ 1);
  }
  return 0;
}
