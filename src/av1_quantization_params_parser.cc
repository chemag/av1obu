/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_quantization_params_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_common.h"

namespace av1obu {

// Parse the quantization params from the supplied buffer.
std::unique_ptr<Av1QuantizationParamsParser::QuantizationParamsState>
Av1QuantizationParamsParser::ParseQuantizationParams(
    const uint8_t* data, size_t length, uint32_t num_planes,
    uint32_t separate_uv_delta_q) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseQuantizationParams(&bit_buffer, num_planes, separate_uv_delta_q);
}

std::unique_ptr<Av1QuantizationParamsParser::QuantizationParamsState>
Av1QuantizationParamsParser::ParseQuantizationParams(
    BitBuffer* bit_buffer, uint32_t num_planes,
    uint32_t separate_uv_delta_q) noexcept {
  // AV1 quantization_params() parser.
  // Section 5.9.12 ("Quantization params syntax") of the AV1 spec.
  auto quantization_params = std::make_unique<QuantizationParamsState>();

  // input parameters
  quantization_params->NumPlanes = num_planes;
  quantization_params->separate_uv_delta_q = separate_uv_delta_q;

  // base_q_idx  f(8)
  if (!bit_buffer->ReadBits(8, quantization_params->base_q_idx)) {
    return nullptr;
  }

  // DeltaQYDc = read_delta_q()
  if (!ReadDeltaQ(bit_buffer, quantization_params->delta_coded_y_dc,
                  quantization_params->delta_q_y_dc)) {
    return nullptr;
  }
  quantization_params->DeltaQYDc = quantization_params->delta_q_y_dc;

  if (num_planes > 1) {
    if (separate_uv_delta_q) {
      // diff_uv_delta  f(1)
      if (!bit_buffer->ReadBits(1, quantization_params->diff_uv_delta)) {
        return nullptr;
      }
    } else {
      quantization_params->diff_uv_delta = 0;
    }
    // DeltaQUDc = read_delta_q()
    if (!ReadDeltaQ(bit_buffer, quantization_params->delta_coded_u_dc,
                    quantization_params->delta_q_u_dc)) {
      return nullptr;
    }
    quantization_params->DeltaQUDc = quantization_params->delta_q_u_dc;
    // DeltaQUAc = read_delta_q()
    if (!ReadDeltaQ(bit_buffer, quantization_params->delta_coded_u_ac,
                    quantization_params->delta_q_u_ac)) {
      return nullptr;
    }
    quantization_params->DeltaQUAc = quantization_params->delta_q_u_ac;
    if (quantization_params->diff_uv_delta) {
      // DeltaQVDc = read_delta_q()
      if (!ReadDeltaQ(bit_buffer, quantization_params->delta_coded_v_dc,
                      quantization_params->delta_q_v_dc)) {
        return nullptr;
      }
      quantization_params->DeltaQVDc = quantization_params->delta_q_v_dc;
      // DeltaQVAc = read_delta_q()
      if (!ReadDeltaQ(bit_buffer, quantization_params->delta_coded_v_ac,
                      quantization_params->delta_q_v_ac)) {
        return nullptr;
      }
      quantization_params->DeltaQVAc = quantization_params->delta_q_v_ac;
    } else {
      quantization_params->DeltaQVDc = quantization_params->DeltaQUDc;
      quantization_params->DeltaQVAc = quantization_params->DeltaQUAc;
    }
  } else {
    quantization_params->DeltaQUDc = 0;
    quantization_params->DeltaQUAc = 0;
    quantization_params->DeltaQVDc = 0;
    quantization_params->DeltaQVAc = 0;
  }

  // using_qmatrix  f(1)
  if (!bit_buffer->ReadBits(1, quantization_params->using_qmatrix)) {
    return nullptr;
  }
  if (quantization_params->using_qmatrix) {
    // qm_y  f(4)
    if (!bit_buffer->ReadBits(4, quantization_params->qm_y)) {
      return nullptr;
    }
    // qm_u  f(4)
    if (!bit_buffer->ReadBits(4, quantization_params->qm_u)) {
      return nullptr;
    }
    if (!separate_uv_delta_q) {
      quantization_params->qm_v = quantization_params->qm_u;
    } else {
      // qm_v  f(4)
      if (!bit_buffer->ReadBits(4, quantization_params->qm_v)) {
        return nullptr;
      }
    }
  }

  return quantization_params;
}

bool Av1QuantizationParamsParser::ReadDeltaQ(BitBuffer* bit_buffer,
                                             uint32_t& delta_coded,
                                             int32_t& delta_q) noexcept {
  // Section 5.9.13 ("Delta quantizer syntax").
  // delta_coded  f(1)
  if (!bit_buffer->ReadBits(1, delta_coded)) {
    return false;
  }
  if (delta_coded) {
    // delta_q  su(1+6)
    if (!ReadSu(bit_buffer, 1 + 6, delta_q)) {
      return false;
    }
  } else {
    delta_q = 0;
  }
  return true;
}

#ifdef FDUMP_DEFINE
void Av1QuantizationParamsParser::QuantizationParamsState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "quantization_params {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "base_q_idx: %" PRIu32, base_q_idx);

  // read_delta_q() pairs (the pointers first, so that the struct packs)
  struct {
    const char* coded_name;
    const char* value_name;
    uint32_t coded;
    int32_t value;
    bool present;
  } deltas[] = {
      {"delta_coded_y_dc", "delta_q_y_dc", delta_coded_y_dc, delta_q_y_dc,
       true},
      {"delta_coded_u_dc", "delta_q_u_dc", delta_coded_u_dc, delta_q_u_dc,
       NumPlanes > 1},
      {"delta_coded_u_ac", "delta_q_u_ac", delta_coded_u_ac, delta_q_u_ac,
       NumPlanes > 1},
      {"delta_coded_v_dc", "delta_q_v_dc", delta_coded_v_dc, delta_q_v_dc,
       NumPlanes > 1 && diff_uv_delta},
      {"delta_coded_v_ac", "delta_q_v_ac", delta_coded_v_ac, delta_q_v_ac,
       NumPlanes > 1 && diff_uv_delta},
  };
  for (size_t i = 0; i < sizeof(deltas) / sizeof(deltas[0]); i++) {
    if (i == 1 && NumPlanes > 1 && separate_uv_delta_q) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "diff_uv_delta: %" PRIu32, diff_uv_delta);
    }
    if (!deltas[i].present) {
      continue;
    }
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "%s: %" PRIu32, deltas[i].coded_name, deltas[i].coded);
    if (deltas[i].coded) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "%s: %" PRId32, deltas[i].value_name, deltas[i].value);
    }
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "using_qmatrix: %" PRIu32, using_qmatrix);
  if (using_qmatrix) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "qm_y: %" PRIu32, qm_y);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "qm_u: %" PRIu32, qm_u);
    if (separate_uv_delta_q) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "qm_v: %" PRIu32, qm_v);
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
