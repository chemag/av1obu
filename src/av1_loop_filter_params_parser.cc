/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_loop_filter_params_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_common.h"

namespace av1obu {

// Parse the loop filter params from the supplied buffer.
std::unique_ptr<Av1LoopFilterParamsParser::LoopFilterParamsState>
Av1LoopFilterParamsParser::ParseLoopFilterParams(
    const uint8_t* data, size_t length, uint32_t num_planes,
    uint32_t coded_lossless, uint32_t allow_intrabc,
    const LoopFilterRefDeltasArray& prev_ref_deltas,
    const LoopFilterModeDeltasArray& prev_mode_deltas) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseLoopFilterParams(&bit_buffer, num_planes, coded_lossless,
                               allow_intrabc, prev_ref_deltas,
                               prev_mode_deltas);
}

std::unique_ptr<Av1LoopFilterParamsParser::LoopFilterParamsState>
Av1LoopFilterParamsParser::ParseLoopFilterParams(
    BitBuffer* bit_buffer, uint32_t num_planes, uint32_t coded_lossless,
    uint32_t allow_intrabc, const LoopFilterRefDeltasArray& prev_ref_deltas,
    const LoopFilterModeDeltasArray& prev_mode_deltas) noexcept {
  // AV1 loop_filter_params() parser.
  // Section 5.9.11 ("Loop filter params syntax") of the AV1 spec.
  auto loop_filter_params = std::make_unique<LoopFilterParamsState>();

  // input parameters
  loop_filter_params->NumPlanes = num_planes;
  loop_filter_params->CodedLossless = coded_lossless;
  loop_filter_params->allow_intrabc = allow_intrabc;
  loop_filter_params->loop_filter_ref_deltas = prev_ref_deltas;
  loop_filter_params->loop_filter_mode_deltas = prev_mode_deltas;

  if (coded_lossless || allow_intrabc) {
    loop_filter_params->loop_filter_level[0] = 0;
    loop_filter_params->loop_filter_level[1] = 0;
    loop_filter_params->loop_filter_ref_deltas =
        GetDefaultLoopFilterRefDeltas();
    for (uint32_t i = 0; i < 2; i++) {
      loop_filter_params->loop_filter_mode_deltas[i] = 0;
    }
    return loop_filter_params;
  }

  // loop_filter_level[0]  f(6)
  if (!bit_buffer->ReadBits(6, loop_filter_params->loop_filter_level[0])) {
    return nullptr;
  }
  // loop_filter_level[1]  f(6)
  if (!bit_buffer->ReadBits(6, loop_filter_params->loop_filter_level[1])) {
    return nullptr;
  }
  if (num_planes > 1) {
    if (loop_filter_params->loop_filter_level[0] ||
        loop_filter_params->loop_filter_level[1]) {
      // loop_filter_level[2]  f(6)
      if (!bit_buffer->ReadBits(6, loop_filter_params->loop_filter_level[2])) {
        return nullptr;
      }
      // loop_filter_level[3]  f(6)
      if (!bit_buffer->ReadBits(6, loop_filter_params->loop_filter_level[3])) {
        return nullptr;
      }
    }
  }
  // loop_filter_sharpness  f(3)
  if (!bit_buffer->ReadBits(3, loop_filter_params->loop_filter_sharpness)) {
    return nullptr;
  }
  // loop_filter_delta_enabled  f(1)
  if (!bit_buffer->ReadBits(1, loop_filter_params->loop_filter_delta_enabled)) {
    return nullptr;
  }
  if (loop_filter_params->loop_filter_delta_enabled == 1) {
    // loop_filter_delta_update  f(1)
    if (!bit_buffer->ReadBits(1,
                              loop_filter_params->loop_filter_delta_update)) {
      return nullptr;
    }
    if (loop_filter_params->loop_filter_delta_update == 1) {
      for (uint32_t i = 0; i < kTotalRefsPerFrame; i++) {
        // update_ref_delta  f(1)
        if (!bit_buffer->ReadBits(1, loop_filter_params->update_ref_delta[i])) {
          return nullptr;
        }
        if (loop_filter_params->update_ref_delta[i] == 1) {
          // loop_filter_ref_deltas[i]  su(1+6)
          if (!ReadSu(bit_buffer, 1 + 6,
                      loop_filter_params->loop_filter_ref_deltas[i])) {
            return nullptr;
          }
        }
      }
      for (uint32_t i = 0; i < 2; i++) {
        // update_mode_delta  f(1)
        if (!bit_buffer->ReadBits(1,
                                  loop_filter_params->update_mode_delta[i])) {
          return nullptr;
        }
        if (loop_filter_params->update_mode_delta[i] == 1) {
          // loop_filter_mode_deltas[i]  su(1+6)
          if (!ReadSu(bit_buffer, 1 + 6,
                      loop_filter_params->loop_filter_mode_deltas[i])) {
            return nullptr;
          }
        }
      }
    }
  }

  return loop_filter_params;
}

#ifdef FDUMP_DEFINE
void Av1LoopFilterParamsParser::LoopFilterParamsState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "loop_filter_params {");
  indent_level = indent_level_incr(indent_level);

  if (IsCoded()) {
    uint32_t num_levels = 2;
    if (NumPlanes > 1 && (loop_filter_level[0] || loop_filter_level[1])) {
      num_levels = 4;
    }
    for (uint32_t i = 0; i < num_levels; i++) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "loop_filter_level[%" PRIu32 "]: %" PRIu32, i,
              loop_filter_level[i]);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "loop_filter_sharpness: %" PRIu32, loop_filter_sharpness);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "loop_filter_delta_enabled: %" PRIu32,
            loop_filter_delta_enabled);

    if (loop_filter_delta_enabled) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "loop_filter_delta_update: %" PRIu32,
              loop_filter_delta_update);
      if (loop_filter_delta_update) {
        fdump_uint32_array(outfp, indent_level, "update_ref_delta",
                           update_ref_delta.data(), update_ref_delta.size());
        for (uint32_t i = 0; i < kTotalRefsPerFrame; i++) {
          if (update_ref_delta[i]) {
            fdump_indent_level(outfp, indent_level);
            fprintf(outfp, "loop_filter_ref_deltas[%" PRIu32 "]: %" PRId32, i,
                    loop_filter_ref_deltas[i]);
          }
        }
        fdump_uint32_array(outfp, indent_level, "update_mode_delta",
                           update_mode_delta.data(), update_mode_delta.size());
        for (uint32_t i = 0; i < 2; i++) {
          if (update_mode_delta[i]) {
            fdump_indent_level(outfp, indent_level);
            fprintf(outfp, "loop_filter_mode_deltas[%" PRIu32 "]: %" PRId32, i,
                    loop_filter_mode_deltas[i]);
          }
        }
      }
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
