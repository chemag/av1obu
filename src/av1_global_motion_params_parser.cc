/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_global_motion_params_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "av1_common.h"

namespace av1obu {

namespace {
// inverse_recenter() (Section 5.9.29). v is a decode_subexp() value, so
// it is never negative, and v & 1 and v >> 1 are v % 2 and v / 2.
int64_t InverseRecenter(int64_t r, int64_t v) {
  if (v > 2 * r) {
    return v;
  } else if (v % 2 != 0) {
    return r - ((v + 1) / 2);
  } else {
    return r + (v / 2);
  }
}

// decode_unsigned_subexp_with_ref() (Section 5.9.27), with v the value
// returned by decode_subexp( mx )
int64_t DecodeUnsignedSubexpWithRef(int64_t mx, int64_t r, int64_t v) {
  if ((r * 2) <= mx) {
    return InverseRecenter(r, v);
  } else {
    return mx - 1 - InverseRecenter(mx - 1 - r, v);
  }
}
}  // namespace

// Parse the global motion params from the supplied buffer.
std::unique_ptr<Av1GlobalMotionParamsParser::GlobalMotionParamsState>
Av1GlobalMotionParamsParser::ParseGlobalMotionParams(
    const uint8_t* data, size_t length, uint32_t frame_is_intra,
    uint32_t allow_high_precision_mv,
    const GmParamsArray& prev_gm_params) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseGlobalMotionParams(&bit_buffer, frame_is_intra,
                                 allow_high_precision_mv, prev_gm_params);
}

std::unique_ptr<Av1GlobalMotionParamsParser::GlobalMotionParamsState>
Av1GlobalMotionParamsParser::ParseGlobalMotionParams(
    BitBuffer* bit_buffer, uint32_t frame_is_intra,
    uint32_t allow_high_precision_mv,
    const GmParamsArray& prev_gm_params) noexcept {
  // AV1 global_motion_params() parser.
  // Section 5.9.24 ("Global motion params syntax") of the AV1 spec.
  auto gm = std::make_unique<GlobalMotionParamsState>();

  // input parameters
  gm->FrameIsIntra = frame_is_intra;
  gm->allow_high_precision_mv = allow_high_precision_mv;
  gm->PrevGmParams = prev_gm_params;

  for (uint32_t ref = LAST_FRAME; ref <= ALTREF_FRAME; ref++) {
    gm->GmType[ref] = IDENTITY;
  }
  gm->gm_params = GetDefaultGmParams();
  if (frame_is_intra) {
    return gm;
  }

  for (uint32_t ref = LAST_FRAME; ref <= ALTREF_FRAME; ref++) {
    uint32_t type;
    // is_global  f(1)
    if (!bit_buffer->ReadBits(1, gm->is_global[ref])) {
      return nullptr;
    }
    if (gm->is_global[ref]) {
      // is_rot_zoom  f(1)
      if (!bit_buffer->ReadBits(1, gm->is_rot_zoom[ref])) {
        return nullptr;
      }
      if (gm->is_rot_zoom[ref]) {
        type = ROTZOOM;
      } else {
        // is_translation  f(1)
        if (!bit_buffer->ReadBits(1, gm->is_translation[ref])) {
          return nullptr;
        }
        type = gm->is_translation[ref] ? TRANSLATION : AFFINE;
      }
    } else {
      type = IDENTITY;
    }
    gm->GmType[ref] = type;

    if (type >= ROTZOOM) {
      if (!ReadGlobalParam(bit_buffer, type, ref, 2, gm.get()) ||
          !ReadGlobalParam(bit_buffer, type, ref, 3, gm.get())) {
        return nullptr;
      }
      if (type == AFFINE) {
        if (!ReadGlobalParam(bit_buffer, type, ref, 4, gm.get()) ||
            !ReadGlobalParam(bit_buffer, type, ref, 5, gm.get())) {
          return nullptr;
        }
      } else {
        gm->gm_params[ref][4] = -gm->gm_params[ref][3];
        gm->gm_params[ref][5] = gm->gm_params[ref][2];
      }
    }
    if (type >= TRANSLATION) {
      if (!ReadGlobalParam(bit_buffer, type, ref, 0, gm.get()) ||
          !ReadGlobalParam(bit_buffer, type, ref, 1, gm.get())) {
        return nullptr;
      }
    }
  }

  return gm;
}

bool Av1GlobalMotionParamsParser::ReadGlobalParam(
    BitBuffer* bit_buffer, uint32_t type, uint32_t ref, uint32_t idx,
    GlobalMotionParamsState* gm) noexcept {
  // Section 5.9.25 ("Global param syntax").
  uint32_t abs_bits = kGmAbsAlphaBits;
  uint32_t prec_bits = kGmAlphaPrecBits;
  if (idx < 2) {
    if (type == TRANSLATION) {
      abs_bits = kGmAbsTransOnlyBits - (gm->allow_high_precision_mv ? 0u : 1u);
      prec_bits =
          kGmTransOnlyPrecBits - (gm->allow_high_precision_mv ? 0u : 1u);
    } else {
      abs_bits = kGmAbsTransBits;
      prec_bits = kGmTransPrecBits;
    }
  }
  uint32_t prec_diff = kWarpedModelPrecBits - prec_bits;
  int64_t round =
      (idx % 3) == 2 ? static_cast<int64_t>(uint64_t{1} << kWarpedModelPrecBits)
                     : 0;
  int64_t sub =
      (idx % 3) == 2 ? static_cast<int64_t>(uint64_t{1} << prec_bits) : 0;
  int64_t mx = static_cast<int64_t>(uint64_t{1} << abs_bits);
  // r = (PrevGmParams[ref][idx] >> precDiff) - sub
  // PrevGmParams can be negative, and the spec's >> is an arithmetic right
  // shift, which is what >> does on a signed value here.
  int64_t r =
      // NOLINTNEXTLINE(bugprone-signed-bitwise): arithmetic shift, as in spec
      (static_cast<int64_t>(gm->PrevGmParams[ref][idx]) >> prec_diff) - sub;

  // decode_signed_subexp_with_ref( low = -mx, high = mx + 1, r )
  // (Section 5.9.26): x = decode_unsigned_subexp_with_ref(high - low,
  // r - low); return x + low
  int64_t low = -mx;
  int64_t high = mx + 1;
  uint32_t v;
  if (!DecodeSubexp(bit_buffer, static_cast<uint32_t>(high - low), v)) {
    return false;
  }
  gm->subexp_value[ref][idx] = v;
  int64_t x = DecodeUnsignedSubexpWithRef(high - low, r - low, v) + low;

  // gm_params[ref][idx] = (decode_signed_subexp_with_ref(...) << precDiff)
  //     + round
  // (a multiplication: x can be negative)
  int64_t value = x * static_cast<int64_t>(uint64_t{1} << prec_diff) + round;
  gm->gm_params[ref][idx] = static_cast<int32_t>(value);
  return true;
}

bool Av1GlobalMotionParamsParser::DecodeSubexp(BitBuffer* bit_buffer,
                                               uint32_t num_syms,
                                               uint32_t& value) noexcept {
  // Section 5.9.28 ("Decode subexp syntax").
  uint32_t i = 0;
  uint32_t mk = 0;
  uint32_t k = 3;
  while (true) {
    uint32_t b2 = i ? k + i - 1 : k;
    uint32_t a = 1u << b2;
    if (num_syms <= mk + 3 * a) {
      // subexp_final_bits  ns(numSyms - mk)
      uint32_t subexp_final_bits;
      if (!ReadNs(bit_buffer, num_syms - mk, subexp_final_bits)) {
        return false;
      }
      value = subexp_final_bits + mk;
      return true;
    } else {
      // subexp_more_bits  f(1)
      uint32_t subexp_more_bits;
      if (!bit_buffer->ReadBits(1, subexp_more_bits)) {
        return false;
      }
      if (subexp_more_bits) {
        i++;
        mk += a;
      } else {
        // subexp_bits  f(b2)
        uint32_t subexp_bits;
        if (!bit_buffer->ReadBits(b2, subexp_bits)) {
          return false;
        }
        value = subexp_bits + mk;
        return true;
      }
    }
  }
}

#ifdef FDUMP_DEFINE
void Av1GlobalMotionParamsParser::GlobalMotionParamsState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "global_motion_params {");
  indent_level = indent_level_incr(indent_level);

  if (!FrameIsIntra) {
    for (uint32_t ref = LAST_FRAME; ref <= ALTREF_FRAME; ref++) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "is_global[%" PRIu32 "]: %" PRIu32, ref, is_global[ref]);
      if (!is_global[ref]) {
        continue;
      }
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "is_rot_zoom[%" PRIu32 "]: %" PRIu32, ref,
              is_rot_zoom[ref]);
      if (!is_rot_zoom[ref]) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "is_translation[%" PRIu32 "]: %" PRIu32, ref,
                is_translation[ref]);
      }
      // the parameters read, in the order of read_global_param()
      static const uint32_t kOrder[kNumGmParams] = {2, 3, 4, 5, 0, 1};
      for (uint32_t i = 0; i < kNumGmParams; i++) {
        uint32_t idx = kOrder[i];
        bool coded = (GmType[ref] >= ROTZOOM && (idx == 2 || idx == 3)) ||
                     (GmType[ref] == AFFINE && (idx == 4 || idx == 5)) ||
                     (GmType[ref] >= TRANSLATION && idx < 2);
        if (coded) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "subexp_value[%" PRIu32 "][%" PRIu32 "]: %" PRIu32,
                  ref, idx, subexp_value[ref][idx]);
        }
      }
      char name[64];
      snprintf(name, sizeof(name), "gm_params[%" PRIu32 "]", ref);
      fdump_int32_array(outfp, indent_level, name, gm_params[ref].data(),
                        gm_params[ref].size());
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
