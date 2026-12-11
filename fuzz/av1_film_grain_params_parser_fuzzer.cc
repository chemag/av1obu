/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// av1_film_grain_params_parser_unittest.cc.
// Do not edit directly.

#include "av1_film_grain_params_parser.h"
#include <memory>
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
  auto film_grain_params = Av1FilmGrainParamsParser::ParseFilmGrainParams(
      data, size, /* film_grain_params_present */ 1,
      /* show_frame */ 1, /* showable_frame */ 0, KEY_FRAME,
      /* mono_chrome */ 0, /* subsampling_x */ 1, /* subsampling_y */ 1,
      /* bitstream_parser_state */ nullptr);
  }
  {
  // the film grain params saved with the frame in slot 1
  Av1BitstreamParserState bitstream_parser_state;
  auto ref_params =
      std::make_shared<Av1FilmGrainParamsParser::FilmGrainParamsState>();
  ref_params->apply_grain = 1;
  ref_params->update_grain = 1;
  ref_params->film_grain_params_ref_idx = 0;
  ref_params->grain_seed = 4615;
  ref_params->num_y_points = 2;
  ref_params->point_y_value = {0, 255};
  ref_params->point_y_scaling = {20, 20};
  ref_params->grain_scaling_minus_8 = 3;
  ref_params->ar_coeff_lag = 3;
  ref_params->overlap_flag = 1;
  bitstream_parser_state.RefGrainParams[1] = ref_params;
  auto film_grain_params = Av1FilmGrainParamsParser::ParseFilmGrainParams(
      data, size, /* film_grain_params_present */ 1,
      /* show_frame */ 1, /* showable_frame */ 1, INTER_FRAME,
      /* mono_chrome */ 0, /* subsampling_x */ 1, /* subsampling_y */ 1,
      &bitstream_parser_state);
  }
  return 0;
}
