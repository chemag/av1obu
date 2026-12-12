/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_common.h"

#include <stdio.h>

#include <atomic>
#include <cinttypes>
#include <cstdint>
#include <string>

namespace av1obu {

std::string ObuTypeToString(uint32_t obu_type) {
  switch (obu_type) {
    case OBU_SEQUENCE_HEADER:
      return "OBU_SEQUENCE_HEADER";
    case OBU_TEMPORAL_DELIMITER:
      return "OBU_TEMPORAL_DELIMITER";
    case OBU_FRAME_HEADER:
      return "OBU_FRAME_HEADER";
    case OBU_TILE_GROUP:
      return "OBU_TILE_GROUP";
    case OBU_METADATA:
      return "OBU_METADATA";
    case OBU_FRAME:
      return "OBU_FRAME";
    case OBU_REDUNDANT_FRAME_HEADER:
      return "OBU_REDUNDANT_FRAME_HEADER";
    case OBU_TILE_LIST:
      return "OBU_TILE_LIST";
    case OBU_PADDING:
      return "OBU_PADDING";
    default:
      return "OBU_RESERVED";
  }
}

std::string FrameTypeToString(uint32_t frame_type) {
  switch (frame_type) {
    case KEY_FRAME:
      return "KEY_FRAME";
    case INTER_FRAME:
      return "INTER_FRAME";
    case INTRA_ONLY_FRAME:
      return "INTRA_ONLY_FRAME";
    case SWITCH_FRAME:
      return "SWITCH_FRAME";
    default:
      return "UNKNOWN";
  }
}

std::string MetadataTypeToString(uint32_t metadata_type) {
  switch (metadata_type) {
    case METADATA_TYPE_HDR_CLL:
      return "METADATA_TYPE_HDR_CLL";
    case METADATA_TYPE_HDR_MDCV:
      return "METADATA_TYPE_HDR_MDCV";
    case METADATA_TYPE_SCALABILITY:
      return "METADATA_TYPE_SCALABILITY";
    case METADATA_TYPE_ITUT_T35:
      return "METADATA_TYPE_ITUT_T35";
    case METADATA_TYPE_TIMECODE:
      return "METADATA_TYPE_TIMECODE";
    default:
      // 6-31: unregistered user private, the rest reserved
      return "METADATA_TYPE_OTHER";
  }
}

std::string SeqProfileToString(uint32_t seq_profile) {
  switch (seq_profile) {
    case 0:
      return "Main";
    case 1:
      return "High";
    case 2:
      return "Professional";
    default:
      return "Reserved";
  }
}

std::string SeqLevelIdxToString(uint32_t seq_level_idx) {
  if (seq_level_idx == 31) {
    return "max";
  }
  if (seq_level_idx > 23) {
    return "reserved";
  }
  return std::to_string(2 + (seq_level_idx >> 2U)) + "." +
         std::to_string(seq_level_idx & 3U);
}

// Section 4.10.5 ("leb128()").
bool ReadLeb128(BitBuffer* bit_buffer, uint64_t& value) noexcept {
  value = 0;
  for (uint32_t i = 0; i < 8; i++) {
    // leb128_byte  f(8)
    uint32_t leb128_byte;
    if (!bit_buffer->ReadBits(8, leb128_byte)) {
      return false;
    }
    value |= (static_cast<uint64_t>(leb128_byte & 0x7fU) << (i * 7));
    if (!(leb128_byte & 0x80U)) {
      // Section 4.10.5: "It is a requirement of bitstream conformance that
      // the value returned from the leb128 parsing process is less than or
      // equal to (1 << 32) - 1."
      if (value > UINT32_MAX) {
#ifdef FPRINT_ERRORS
        fprintf(stderr, "invalid leb128: value larger than 2^32 - 1\n");
#endif  // FPRINT_ERRORS
        return false;
      }
      return true;
    }
  }
  // Section 4.10.5: "It is a requirement of bitstream conformance that the
  // most significant bit of leb128_byte is equal to 0 if i is equal to 7."
#ifdef FPRINT_ERRORS
  fprintf(stderr, "invalid leb128: more than 8 bytes\n");
#endif  // FPRINT_ERRORS
  return false;
}

// Section 4.10.3 ("uvlc()").
bool ReadUvlc(BitBuffer* bit_buffer, uint32_t& value) noexcept {
  uint32_t leading_zeros = 0;
  while (true) {
    // done  f(1)
    uint32_t done;
    if (!bit_buffer->ReadBits(1, done)) {
      return false;
    }
    if (done) {
      break;
    }
    leading_zeros++;
    if (leading_zeros >= 32) {
      // Section 4.10.3: "If leadingZeros is greater than or equal to 32,
      // the value returned is (1 << 32) - 1". Keep reading the zeros.
      continue;
    }
  }
  if (leading_zeros >= 32) {
    value = UINT32_MAX;
    return true;
  }
  if (leading_zeros == 0) {
    value = 0;
    return true;
  }
  // uvlc_value  f(leadingZeros)
  uint32_t uvlc_value;
  if (!bit_buffer->ReadBits(leading_zeros, uvlc_value)) {
    return false;
  }
  value = uvlc_value + ((1u << leading_zeros) - 1);
  return true;
}

bool ReadF(BitBuffer* bit_buffer, size_t n, uint32_t& value) noexcept {
  if (n == 0) {
    value = 0;
    return true;
  }
  return bit_buffer->ReadBits(n, value);
}

// Section 4.10.6 ("su(n)").
bool ReadSu(BitBuffer* bit_buffer, size_t n, int32_t& value) noexcept {
  if (n == 0 || n > 32) {
    return false;
  }
  uint32_t bits;
  if (!bit_buffer->ReadBits(n, bits)) {
    return false;
  }
  // value = f(n); signMask = 1 << (n - 1);
  // if (value & signMask) value = value - 2 * signMask
  const uint64_t sign_mask = uint64_t{1} << (n - 1);
  int64_t svalue = static_cast<int64_t>(bits);
  if ((bits & sign_mask) != 0) {
    svalue -= 2 * static_cast<int64_t>(sign_mask);
  }
  value = static_cast<int32_t>(svalue);
  return true;
}

// Section 4.10.7 ("ns(n)").
bool ReadNs(BitBuffer* bit_buffer, uint32_t n, uint32_t& value) noexcept {
  if (n == 0) {
    return false;
  }
  // w = FloorLog2(n) + 1; m = (1 << w) - n
  uint32_t w = FloorLog2(n) + 1;
  uint64_t m = (static_cast<uint64_t>(1) << w) - n;
  // v  f(w - 1)
  uint32_t v;
  if (!ReadF(bit_buffer, w - 1, v)) {
    return false;
  }
  if (v < m) {
    value = v;
    return true;
  }
  // extra_bit  f(1)
  uint32_t extra_bit;
  if (!bit_buffer->ReadBits(1, extra_bit)) {
    return false;
  }
  value =
      static_cast<uint32_t>((static_cast<uint64_t>(v) << 1U) - m + extra_bit);
  return true;
}

// Section 4.10.4 ("le(n)").
bool ReadLe(BitBuffer* bit_buffer, size_t n, uint64_t& value) noexcept {
  if (n == 0 || n > 8) {
    return false;
  }
  value = 0;
  for (size_t i = 0; i < n; i++) {
    // byte  f(8)
    uint32_t byte;
    if (!bit_buffer->ReadBits(8, byte)) {
      return false;
    }
    value |= static_cast<uint64_t>(byte) << (i * 8);
  }
  return true;
}

// Section 4.7: "FloorLog2( x ): [...] x is greater than 0"
uint32_t FloorLog2(uint32_t x) noexcept {
  uint32_t s = 0;
  while (x > 1) {
    x >>= 1U;
    s++;
  }
  return s;
}

// Section 5.9.16: tile_log2( blkSize, target ) {
//   for ( k = 0; ( blkSize << k ) < target; k++ ) { }
//   return k
// }
uint32_t TileLog2(uint32_t blk_size, uint32_t target) noexcept {
  uint32_t k = 0;
  // the shift is done in 64 bits, and k capped, so that a bitstream-chosen
  // target cannot overflow it
  while (k < 32 && (static_cast<uint64_t>(blk_size) << k) < target) {
    k++;
  }
  return k;
}

GmParamsArray GetDefaultGmParams() noexcept {
  GmParamsArray gm_params;
  for (auto& params : gm_params) {
    for (uint32_t i = 0; i < kNumGmParams; i++) {
      // ( i % 3 == 2 ) ? 1 << WARPEDMODEL_PREC_BITS : 0
      params[i] =
          (i % 3 == 2) ? static_cast<int32_t>(1U << kWarpedModelPrecBits) : 0;
    }
  }
  return gm_params;
}

LoopFilterRefDeltasArray GetDefaultLoopFilterRefDeltas() noexcept {
  LoopFilterRefDeltasArray deltas;
  deltas[INTRA_FRAME] = 1;
  deltas[LAST_FRAME] = 0;
  deltas[LAST2_FRAME] = 0;
  deltas[LAST3_FRAME] = 0;
  deltas[BWDREF_FRAME] = 0;
  deltas[GOLDEN_FRAME] = -1;
  deltas[ALTREF_FRAME] = -1;
  deltas[ALTREF2_FRAME] = -1;
  return deltas;
}

bool byte_aligned(BitBuffer* bit_buffer) noexcept {
  size_t out_byte_offset, out_bit_offset;
  bit_buffer->GetCurrentOffset(&out_byte_offset, &out_bit_offset);
  return (out_bit_offset == 0);
}

size_t get_current_offset(BitBuffer* bit_buffer) noexcept {
  size_t out_byte_offset, out_bit_offset;
  bit_buffer->GetCurrentOffset(&out_byte_offset, &out_bit_offset);
  return out_byte_offset + ((out_bit_offset == 0) ? 0 : 1);
}

bool byte_alignment(BitBuffer* bit_buffer) noexcept {
  while (!byte_aligned(bit_buffer)) {
    // zero_bit  f(1)
    uint32_t zero_bit;
    if (!bit_buffer->ReadBits(1, zero_bit)) {
      return false;
    }
    if (zero_bit != 0) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid byte_alignment(): non-zero bit\n");
#endif  // FPRINT_ERRORS
      return false;
    }
  }
  return true;
}

#if defined(FDUMP_DEFINE)
int indent_level_incr(int indent_level) {
  return (indent_level == -1) ? -1 : (indent_level + 1);
}

int indent_level_decr(int indent_level) {
  return (indent_level == -1) ? -1 : (indent_level - 1);
}

void fdump_indent_level(FILE* outfp, int indent_level) {
  if (indent_level == -1) {
    // no indent
    fprintf(outfp, " ");
    return;
  }
  fprintf(outfp, "\n");
  fprintf(outfp, "%*s", 2 * indent_level, "");
}

void fdump_unimplemented(FILE* outfp, const char* structure) {
  // note that this goes to outfp, not to stderr: a dump of a bitstream we
  // do not fully support is still a dump, not an error
  fprintf(outfp, "%s { unimplemented }", structure);
}

void fdump_uint32_array(FILE* outfp, int indent_level, const char* name,
                        const uint32_t* values, size_t num_values) {
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "%s {", name);
  for (size_t i = 0; i < num_values; i++) {
    fprintf(outfp, " %" PRIu32, values[i]);
  }
  fprintf(outfp, " }");
}

void fdump_int32_array(FILE* outfp, int indent_level, const char* name,
                       const int32_t* values, size_t num_values) {
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "%s {", name);
  for (size_t i = 0; i < num_values; i++) {
    fprintf(outfp, " %" PRId32, values[i]);
  }
  fprintf(outfp, " }");
}
#endif  // FDUMP_DEFINE

namespace {
std::atomic<uint32_t> unimplemented_count{0};
}  // namespace

void report_unimplemented(const char* structure, const char* context) noexcept {
  unimplemented_count.fetch_add(1, std::memory_order_relaxed);
#ifdef FPRINT_ERRORS
  fprintf(stderr, "error: unimplemented %s in %s\n", structure, context);
#else
  (void)structure;
  (void)context;
#endif  // FPRINT_ERRORS
}

uint32_t get_unimplemented_count() noexcept {
  return unimplemented_count.load(std::memory_order_relaxed);
}

void reset_unimplemented_count() noexcept {
  unimplemented_count.store(0, std::memory_order_relaxed);
}

}  // namespace av1obu
