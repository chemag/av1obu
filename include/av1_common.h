/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rtc_common.h"

namespace av1obu {

// General note: this is based on the AV1 Bitstream & Decoding Process
// Specification, Version 1.0.0 with Errata 1 (2019-01-08).
// https://aomediacodec.github.io/av1-spec/av1-spec.pdf

// Section 6.2.2 ("OBU header semantics"), Table "obu_type".
enum ObuType : uint8_t {
  OBU_RESERVED_0 = 0,
  OBU_SEQUENCE_HEADER = 1,
  OBU_TEMPORAL_DELIMITER = 2,
  OBU_FRAME_HEADER = 3,
  OBU_TILE_GROUP = 4,
  OBU_METADATA = 5,
  OBU_FRAME = 6,
  OBU_REDUNDANT_FRAME_HEADER = 7,
  OBU_TILE_LIST = 8,
  OBU_RESERVED_9 = 9,
  OBU_RESERVED_10 = 10,
  OBU_RESERVED_11 = 11,
  OBU_RESERVED_12 = 12,
  OBU_RESERVED_13 = 13,
  OBU_RESERVED_14 = 14,
  OBU_PADDING = 15,
};

std::string ObuTypeToString(uint32_t obu_type);

// Section 6.8.2 ("Uncompressed header semantics"), Table "frame_type".
enum FrameType : uint8_t {
  KEY_FRAME = 0,
  INTER_FRAME = 1,
  INTRA_ONLY_FRAME = 2,
  SWITCH_FRAME = 3,
};

std::string FrameTypeToString(uint32_t frame_type);

// Section 6.7.1 ("Metadata OBU semantics"), Table "metadata_type".
enum MetadataType : uint32_t {
  METADATA_TYPE_RESERVED_0 = 0,
  METADATA_TYPE_HDR_CLL = 1,
  METADATA_TYPE_HDR_MDCV = 2,
  METADATA_TYPE_SCALABILITY = 3,
  METADATA_TYPE_ITUT_T35 = 4,
  METADATA_TYPE_TIMECODE = 5,
};

std::string MetadataTypeToString(uint32_t metadata_type);

// Section 6.4.1 ("General sequence header OBU semantics"), seq_profile.
std::string SeqProfileToString(uint32_t seq_profile);

// Annex A.3 ("Levels"): seq_level_idx to level ("2.0" for 0, "2.1" for 1,
// ..., "7.3" for 23), or "max" for 31 (no level-based constraints).
std::string SeqLevelIdxToString(uint32_t seq_level_idx);

// Section 6.4.2 ("Color config semantics"), Table "color_primaries".
enum ColorPrimaries : uint8_t {
  CP_BT_709 = 1,
  CP_UNSPECIFIED = 2,
  CP_BT_470_M = 4,
  CP_BT_470_B_G = 5,
  CP_BT_601 = 6,
  CP_SMPTE_240 = 7,
  CP_GENERIC_FILM = 8,
  CP_BT_2020 = 9,
  CP_XYZ = 10,
  CP_SMPTE_431 = 11,
  CP_SMPTE_432 = 12,
  CP_EBU_3213 = 22,
};

// Section 6.4.2 ("Color config semantics"), Table
// "transfer_characteristics".
enum TransferCharacteristics : uint8_t {
  TC_RESERVED_0 = 0,
  TC_BT_709 = 1,
  TC_UNSPECIFIED = 2,
  TC_RESERVED_3 = 3,
  TC_BT_470_M = 4,
  TC_BT_470_B_G = 5,
  TC_BT_601 = 6,
  TC_SMPTE_240 = 7,
  TC_LINEAR = 8,
  TC_LOG_100 = 9,
  TC_LOG_100_SQRT10 = 10,
  TC_IEC_61966 = 11,
  TC_BT_1361 = 12,
  TC_SRGB = 13,
  TC_BT_2020_10_BIT = 14,
  TC_BT_2020_12_BIT = 15,
  TC_SMPTE_2084 = 16,
  TC_SMPTE_428 = 17,
  TC_HLG = 18,
};

// Section 6.4.2 ("Color config semantics"), Table "matrix_coefficients".
enum MatrixCoefficients : uint8_t {
  MC_IDENTITY = 0,
  MC_BT_709 = 1,
  MC_UNSPECIFIED = 2,
  MC_RESERVED_3 = 3,
  MC_FCC = 4,
  MC_BT_470_B_G = 5,
  MC_BT_601 = 6,
  MC_SMPTE_240 = 7,
  MC_SMPTE_YCGCO = 8,
  MC_BT_2020_NCL = 9,
  MC_BT_2020_CL = 10,
  MC_SMPTE_2085 = 11,
  MC_CHROMAT_NCL = 12,
  MC_CHROMAT_CL = 13,
  MC_ICTCP = 14,
};

// Section 6.4.2 ("Color config semantics"), Table
// "chroma_sample_position".
enum ChromaSamplePosition : uint8_t {
  CSP_UNKNOWN = 0,
  CSP_VERTICAL = 1,
  CSP_COLOCATED = 2,
  CSP_RESERVED = 3,
};

// Section 3 ("Symbols and abbreviated terms").
const uint32_t kSelectScreenContentTools = 2;
const uint32_t kSelectIntegerMv = 2;
const uint32_t kPrimaryRefNone = 7;
const uint32_t kNumRefFrames = 8;

// Section 4.10 ("Descriptors").
// leb128(): unsigned integer, little-endian base 128 (up to 8 bytes).
bool ReadLeb128(BitBuffer* bit_buffer, uint64_t& value) noexcept;
// uvlc(): variable length unsigned n-bit number.
bool ReadUvlc(BitBuffer* bit_buffer, uint32_t& value) noexcept;

// Section 5.3.4 ("Trailing bits syntax") helpers.
bool byte_aligned(BitBuffer* bit_buffer) noexcept;
size_t get_current_offset(BitBuffer* bit_buffer) noexcept;

#if defined(FDUMP_DEFINE)
// fdump() indentation help
int indent_level_incr(int indent_level);
int indent_level_decr(int indent_level);
void fdump_indent_level(FILE* outfp, int indent_level);
// fdump() marker for a syntax structure that we do not parse yet
void fdump_unimplemented(FILE* outfp, const char* structure);
#endif  // FDUMP_DEFINE

// Report a syntax structure that we do not parse yet, e.g.
//   report_unimplemented("tile_group_obu()", "obu()")
// The count is process-wide: reset it before a parse if you mean to check
// it after one.
void report_unimplemented(const char* structure, const char* context) noexcept;
uint32_t get_unimplemented_count() noexcept;
void reset_unimplemented_count() noexcept;

// Generic Parsing Options
struct ParsingOptions {
  bool add_offset;
  bool add_length;
  bool add_parsed_length;
  ParsingOptions()
      : add_offset(true), add_length(true), add_parsed_length(true) {}
};

}  // namespace av1obu
