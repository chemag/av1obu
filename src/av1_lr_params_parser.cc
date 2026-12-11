/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_lr_params_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_common.h"

namespace av1obu {

const uint32_t Av1LrParamsParser::kRemapLrType[4] = {
    RESTORE_NONE, RESTORE_SWITCHABLE, RESTORE_WIENER, RESTORE_SGRPROJ};

// Parse the loop restoration params from the supplied buffer.
std::unique_ptr<Av1LrParamsParser::LrParamsState>
Av1LrParamsParser::ParseLrParams(const uint8_t* data, size_t length,
                                 uint32_t num_planes, uint32_t all_lossless,
                                 uint32_t allow_intrabc,
                                 uint32_t enable_restoration,
                                 uint32_t use_128x128_superblock,
                                 uint32_t subsampling_x,
                                 uint32_t subsampling_y) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseLrParams(&bit_buffer, num_planes, all_lossless, allow_intrabc,
                       enable_restoration, use_128x128_superblock,
                       subsampling_x, subsampling_y);
}

std::unique_ptr<Av1LrParamsParser::LrParamsState>
Av1LrParamsParser::ParseLrParams(BitBuffer* bit_buffer, uint32_t num_planes,
                                 uint32_t all_lossless, uint32_t allow_intrabc,
                                 uint32_t enable_restoration,
                                 uint32_t use_128x128_superblock,
                                 uint32_t subsampling_x,
                                 uint32_t subsampling_y) noexcept {
  if (num_planes > kMaxNumPlanes) {
    return nullptr;
  }

  // AV1 lr_params() parser.
  // Section 5.9.20 ("Loop restoration params syntax") of the AV1 spec.
  auto lr_params = std::make_unique<LrParamsState>();

  // input parameters
  lr_params->NumPlanes = num_planes;
  lr_params->AllLossless = all_lossless;
  lr_params->allow_intrabc = allow_intrabc;
  lr_params->enable_restoration = enable_restoration;
  lr_params->use_128x128_superblock = use_128x128_superblock;
  lr_params->subsampling_x = subsampling_x;
  lr_params->subsampling_y = subsampling_y;

  if (all_lossless || allow_intrabc || !enable_restoration) {
    lr_params->FrameRestorationType.fill(RESTORE_NONE);
    lr_params->UsesLr = 0;
    return lr_params;
  }

  lr_params->UsesLr = 0;
  lr_params->usesChromaLr = 0;
  for (uint32_t i = 0; i < num_planes; i++) {
    // lr_type  f(2)
    if (!bit_buffer->ReadBits(2, lr_params->lr_type[i])) {
      return nullptr;
    }
    lr_params->FrameRestorationType[i] = kRemapLrType[lr_params->lr_type[i]];
    if (lr_params->FrameRestorationType[i] != RESTORE_NONE) {
      lr_params->UsesLr = 1;
      if (i > 0) {
        lr_params->usesChromaLr = 1;
      }
    }
  }

  if (lr_params->UsesLr) {
    if (use_128x128_superblock) {
      // lr_unit_shift  f(1)
      if (!bit_buffer->ReadBits(1, lr_params->lr_unit_shift)) {
        return nullptr;
      }
      lr_params->lr_unit_shift++;
    } else {
      // lr_unit_shift  f(1)
      if (!bit_buffer->ReadBits(1, lr_params->lr_unit_shift)) {
        return nullptr;
      }
      if (lr_params->lr_unit_shift) {
        // lr_unit_extra_shift  f(1)
        if (!bit_buffer->ReadBits(1, lr_params->lr_unit_extra_shift)) {
          return nullptr;
        }
        lr_params->lr_unit_shift += lr_params->lr_unit_extra_shift;
      }
    }
    lr_params->LoopRestorationSize[0] =
        kRestorationTileSizeMax >> (2 - lr_params->lr_unit_shift);
    if (subsampling_x && subsampling_y && lr_params->usesChromaLr) {
      // lr_uv_shift  f(1)
      if (!bit_buffer->ReadBits(1, lr_params->lr_uv_shift)) {
        return nullptr;
      }
    } else {
      lr_params->lr_uv_shift = 0;
    }
    lr_params->LoopRestorationSize[1] =
        lr_params->LoopRestorationSize[0] >> lr_params->lr_uv_shift;
    lr_params->LoopRestorationSize[2] =
        lr_params->LoopRestorationSize[0] >> lr_params->lr_uv_shift;
  }

  return lr_params;
}

#ifdef FDUMP_DEFINE
void Av1LrParamsParser::LrParamsState::fdump(FILE* outfp,
                                             int indent_level) const {
  fprintf(outfp, "lr_params {");
  indent_level = indent_level_incr(indent_level);

  if (IsCoded()) {
    fdump_uint32_array(outfp, indent_level, "lr_type", lr_type.data(),
                       NumPlanes);
    if (UsesLr) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "lr_unit_shift: %" PRIu32, lr_unit_shift);
      if (!use_128x128_superblock && lr_unit_shift > 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "lr_unit_extra_shift: %" PRIu32, lr_unit_extra_shift);
      }
      if (subsampling_x && subsampling_y && usesChromaLr) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "lr_uv_shift: %" PRIu32, lr_uv_shift);
      }
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
