/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_cdef_params_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_common.h"

namespace av1obu {

// Parse the CDEF params from the supplied buffer.
std::unique_ptr<Av1CdefParamsParser::CdefParamsState>
Av1CdefParamsParser::ParseCdefParams(const uint8_t* data, size_t length,
                                     uint32_t num_planes,
                                     uint32_t coded_lossless,
                                     uint32_t allow_intrabc,
                                     uint32_t enable_cdef) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseCdefParams(&bit_buffer, num_planes, coded_lossless, allow_intrabc,
                         enable_cdef);
}

std::unique_ptr<Av1CdefParamsParser::CdefParamsState>
Av1CdefParamsParser::ParseCdefParams(BitBuffer* bit_buffer, uint32_t num_planes,
                                     uint32_t coded_lossless,
                                     uint32_t allow_intrabc,
                                     uint32_t enable_cdef) noexcept {
  // AV1 cdef_params() parser.
  // Section 5.9.19 ("CDEF params syntax") of the AV1 spec.
  auto cdef_params = std::make_unique<CdefParamsState>();

  // input parameters
  cdef_params->NumPlanes = num_planes;
  cdef_params->CodedLossless = coded_lossless;
  cdef_params->allow_intrabc = allow_intrabc;
  cdef_params->enable_cdef = enable_cdef;

  if (coded_lossless || allow_intrabc || !enable_cdef) {
    cdef_params->cdef_bits = 0;
    cdef_params->cdef_y_pri_strength.push_back(0);
    cdef_params->cdef_y_sec_strength.push_back(0);
    cdef_params->cdef_uv_pri_strength.push_back(0);
    cdef_params->cdef_uv_sec_strength.push_back(0);
    cdef_params->CdefDamping = 3;
    return cdef_params;
  }

  // cdef_damping_minus_3  f(2)
  if (!bit_buffer->ReadBits(2, cdef_params->cdef_damping_minus_3)) {
    return nullptr;
  }
  cdef_params->CdefDamping = cdef_params->cdef_damping_minus_3 + 3;
  // cdef_bits  f(2)
  if (!bit_buffer->ReadBits(2, cdef_params->cdef_bits)) {
    return nullptr;
  }
  for (uint32_t i = 0; i < (1u << cdef_params->cdef_bits); i++) {
    uint32_t bits_tmp;
    // cdef_y_pri_strength[i]  f(4)
    if (!bit_buffer->ReadBits(4, bits_tmp)) {
      return nullptr;
    }
    cdef_params->cdef_y_pri_strength.push_back(bits_tmp);
    // cdef_y_sec_strength[i]  f(2)
    if (!bit_buffer->ReadBits(2, bits_tmp)) {
      return nullptr;
    }
    cdef_params->cdef_y_sec_strength.push_back(bits_tmp);
    if (num_planes > 1) {
      // cdef_uv_pri_strength[i]  f(4)
      if (!bit_buffer->ReadBits(4, bits_tmp)) {
        return nullptr;
      }
      cdef_params->cdef_uv_pri_strength.push_back(bits_tmp);
      // cdef_uv_sec_strength[i]  f(2)
      if (!bit_buffer->ReadBits(2, bits_tmp)) {
        return nullptr;
      }
      cdef_params->cdef_uv_sec_strength.push_back(bits_tmp);
    }
  }

  return cdef_params;
}

#ifdef FDUMP_DEFINE
void Av1CdefParamsParser::CdefParamsState::fdump(FILE* outfp,
                                                 int indent_level) const {
  fprintf(outfp, "cdef_params {");
  indent_level = indent_level_incr(indent_level);

  if (IsCoded()) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "cdef_damping_minus_3: %" PRIu32, cdef_damping_minus_3);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "cdef_bits: %" PRIu32, cdef_bits);
    fdump_uint32_array(outfp, indent_level, "cdef_y_pri_strength",
                       cdef_y_pri_strength.data(), cdef_y_pri_strength.size());
    fdump_uint32_array(outfp, indent_level, "cdef_y_sec_strength",
                       cdef_y_sec_strength.data(), cdef_y_sec_strength.size());
    if (NumPlanes > 1) {
      fdump_uint32_array(outfp, indent_level, "cdef_uv_pri_strength",
                         cdef_uv_pri_strength.data(),
                         cdef_uv_pri_strength.size());
      fdump_uint32_array(outfp, indent_level, "cdef_uv_sec_strength",
                         cdef_uv_sec_strength.data(),
                         cdef_uv_sec_strength.size());
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
