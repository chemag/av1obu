/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <array>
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
const uint32_t kRefsPerFrame = 7;
const uint32_t kTotalRefsPerFrame = 8;
const uint32_t kMaxSegments = 8;
const uint32_t kSegLvlMax = 8;
const uint32_t kSegLvlAltQ = 0;
const uint32_t kSegLvlRefFrame = 5;
const uint32_t kMaxLoopFilter = 63;
const uint32_t kSuperresNum = 8;
const uint32_t kSuperresDenomMin = 9;
const uint32_t kSuperresDenomBits = 3;
const uint32_t kMaxTileWidth = 4096;
const uint32_t kMaxTileArea = 4096 * 2304;
const uint32_t kMaxTileRows = 64;
const uint32_t kMaxTileCols = 64;
const uint32_t kWarpedModelPrecBits = 16;
const uint32_t kGmAbsTransBits = 12;
const uint32_t kGmAbsTransOnlyBits = 9;
const uint32_t kGmAbsAlphaBits = 12;
const uint32_t kGmAlphaPrecBits = 15;
const uint32_t kGmTransPrecBits = 6;
const uint32_t kGmTransOnlyPrecBits = 3;
const uint32_t kRestorationTileSizeMax = 256;
const uint32_t kMaxNumPlanes = 3;
const uint32_t kNumGmParams = 6;

// Section 3 ("Symbols and abbreviated terms"): reference frame names.
enum RefFrame : uint8_t {
  INTRA_FRAME = 0,
  LAST_FRAME = 1,
  LAST2_FRAME = 2,
  LAST3_FRAME = 3,
  GOLDEN_FRAME = 4,
  BWDREF_FRAME = 5,
  ALTREF2_FRAME = 6,
  ALTREF_FRAME = 7,
};

// Section 6.8.17 ("Global motion params semantics"): warp model types.
enum WarpModelType : uint8_t {
  IDENTITY = 0,
  TRANSLATION = 1,
  ROTZOOM = 2,
  AFFINE = 3,
};

// Section 6.8.9 ("Interpolation filter semantics"), Table
// "interpolation_filter".
enum InterpolationFilter : uint8_t {
  EIGHTTAP = 0,
  EIGHTTAP_SMOOTH = 1,
  EIGHTTAP_SHARP = 2,
  BILINEAR = 3,
  SWITCHABLE = 4,
};

// Section 6.8.21 ("TX mode semantics"), Table "TxMode".
enum TxMode : uint8_t {
  ONLY_4X4 = 0,
  TX_MODE_LARGEST = 1,
  TX_MODE_SELECT = 2,
};

// Section 6.10.15 ("Loop restoration params semantics"), Table
// "FrameRestorationType".
enum FrameRestorationType : uint8_t {
  RESTORE_NONE = 0,
  RESTORE_WIENER = 1,
  RESTORE_SGRPROJ = 2,
  RESTORE_SWITCHABLE = 3,
};

// Section 6.7.5 ("Metadata scalability semantics"), Table
// "scalability_mode_idc".
const uint32_t kScalabilitySs = 14;

// Fixed-size arrays of the frame header state that a frame saves into a
// reference slot, and that a later frame loads (Sections 7.20 and 7.21).
// gm_params[ref][j] (Section 5.9.24), indexed by ref = 0..ALTREF_FRAME
// (entry 0, INTRA_FRAME, is unused).
using GmParamsArray =
    std::array<std::array<int32_t, kNumGmParams>, kTotalRefsPerFrame>;
// FeatureEnabled[i][j] and FeatureData[i][j] (Section 5.9.14).
using SegmentationFeatureArray =
    std::array<std::array<int32_t, kSegLvlMax>, kMaxSegments>;
// loop_filter_ref_deltas[] and loop_filter_mode_deltas[] (Section 5.9.11).
using LoopFilterRefDeltasArray = std::array<int32_t, kTotalRefsPerFrame>;
using LoopFilterModeDeltasArray = std::array<int32_t, 2>;

// default (identity) global motion parameters: setup_past_independence()
// (Section 6.8.2) and global_motion_params() (Section 5.9.24)
GmParamsArray GetDefaultGmParams() noexcept;
// default loop filter deltas: setup_past_independence() (Section 6.8.2)
LoopFilterRefDeltasArray GetDefaultLoopFilterRefDeltas() noexcept;

// Section 4.10 ("Descriptors").
// leb128(): unsigned integer, little-endian base 128 (up to 8 bytes).
bool ReadLeb128(BitBuffer* bit_buffer, uint64_t& value) noexcept;
// uvlc(): variable length unsigned n-bit number.
bool ReadUvlc(BitBuffer* bit_buffer, uint32_t& value) noexcept;

// f(n): unsigned n-bit number, MSB first. Unlike BitBuffer::ReadBits(),
// accepts n = 0 (reads nothing, returns 0): the spec reads f(0) in a few
// places (e.g. order_hint with OrderHintBits = 0, feature_value of a
// segmentation feature with 0 bits).
bool ReadF(BitBuffer* bit_buffer, size_t n, uint32_t& value) noexcept;
// su(n): signed integer converted from n bits (Section 4.10.6).
bool ReadSu(BitBuffer* bit_buffer, size_t n, int32_t& value) noexcept;
// ns(n): unsigned encoded integer with maximum value n - 1 (Section
// 4.10.7).
bool ReadNs(BitBuffer* bit_buffer, uint32_t n, uint32_t& value) noexcept;
// le(n): unsigned little-endian n-byte number (Section 4.10.4).
bool ReadLe(BitBuffer* bit_buffer, size_t n, uint64_t& value) noexcept;

// Section 4.7 ("Mathematical functions").
uint32_t FloorLog2(uint32_t x) noexcept;
// Section 5.9.16 ("Tile size calculation function").
uint32_t TileLog2(uint32_t blk_size, uint32_t target) noexcept;

// Section 5.3.4 ("Trailing bits syntax") helpers.
bool byte_aligned(BitBuffer* bit_buffer) noexcept;
size_t get_current_offset(BitBuffer* bit_buffer) noexcept;
// Section 5.3.5 ("Byte alignment syntax"): read zero_bit until the next
// byte boundary. Returns false if a bit is not zero (Section 6.2.6: "It is
// a requirement of bitstream conformance that zero_bit is equal to 0").
bool byte_alignment(BitBuffer* bit_buffer) noexcept;

#if defined(FDUMP_DEFINE)
// fdump() indentation help
int indent_level_incr(int indent_level);
int indent_level_decr(int indent_level);
void fdump_indent_level(FILE* outfp, int indent_level);
// fdump() marker for a syntax structure that we do not parse yet
void fdump_unimplemented(FILE* outfp, const char* structure);
// fdump() a list of values as "name { v0 v1 ... }"
void fdump_uint32_array(FILE* outfp, int indent_level, const char* name,
                        const uint32_t* values, size_t num_values);
void fdump_int32_array(FILE* outfp, int indent_level, const char* name,
                       const int32_t* values, size_t num_values);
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
