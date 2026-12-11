/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_metadata_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_common.h"

namespace av1obu {

// Parse the metadata OBU from the supplied buffer.
std::unique_ptr<Av1MetadataParser::MetadataState>
Av1MetadataParser::ParseMetadata(const uint8_t* data, size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseMetadata(&bit_buffer);
}

std::unique_ptr<Av1MetadataParser::MetadataState>
Av1MetadataParser::ParseMetadata(BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;

  // AV1 metadata_obu() parser.
  // Section 5.8.1 ("General metadata OBU syntax") of the AV1 spec.
  auto metadata = std::make_unique<MetadataState>();

  // metadata_type  leb128()
  if (!ReadLeb128(bit_buffer, metadata->metadata_type)) {
    return nullptr;
  }

  switch (metadata->metadata_type) {
    case METADATA_TYPE_HDR_CLL:
      // metadata_hdr_cll()
      // Section 5.8.3 ("Metadata high dynamic range content light level
      // syntax").
      // max_cll  f(16)
      if (!bit_buffer->ReadBits(16, metadata->max_cll)) {
        return nullptr;
      }
      // max_fall  f(16)
      if (!bit_buffer->ReadBits(16, metadata->max_fall)) {
        return nullptr;
      }
      break;

    case METADATA_TYPE_HDR_MDCV:
      // metadata_hdr_mdcv()
      // Section 5.8.4 ("Metadata high dynamic range mastering display color
      // volume syntax").
      for (uint32_t i = 0; i < 3; i++) {
        // primary_chromaticity_x[i]  f(16)
        if (!bit_buffer->ReadBits(16, bits_tmp)) {
          return nullptr;
        }
        metadata->primary_chromaticity_x.push_back(bits_tmp);
        // primary_chromaticity_y[i]  f(16)
        if (!bit_buffer->ReadBits(16, bits_tmp)) {
          return nullptr;
        }
        metadata->primary_chromaticity_y.push_back(bits_tmp);
      }
      // white_point_chromaticity_x  f(16)
      if (!bit_buffer->ReadBits(16, metadata->white_point_chromaticity_x)) {
        return nullptr;
      }
      // white_point_chromaticity_y  f(16)
      if (!bit_buffer->ReadBits(16, metadata->white_point_chromaticity_y)) {
        return nullptr;
      }
      // luminance_max  f(32)
      if (!bit_buffer->ReadBits(32, metadata->luminance_max)) {
        return nullptr;
      }
      // luminance_min  f(32)
      if (!bit_buffer->ReadBits(32, metadata->luminance_min)) {
        return nullptr;
      }
      break;

    case METADATA_TYPE_ITUT_T35:
      // metadata_itut_t35()
      // Section 5.8.2 ("Metadata ITUT T35 syntax").
      // itu_t_t35_country_code  f(8)
      if (!bit_buffer->ReadBits(8, metadata->itu_t_t35_country_code)) {
        return nullptr;
      }
      if (metadata->itu_t_t35_country_code == 0xFF) {
        // itu_t_t35_country_code_extension_byte  f(8)
        if (!bit_buffer->ReadBits(
                8, metadata->itu_t_t35_country_code_extension_byte)) {
          return nullptr;
        }
      }
      // itu_t_t35_payload_bytes: opaque, defined by the country code owner
      break;

    case METADATA_TYPE_SCALABILITY:
      if (!ParseMetadataScalability(bit_buffer, metadata.get())) {
        return nullptr;
      }
      break;

    case METADATA_TYPE_TIMECODE:
      if (!ParseMetadataTimecode(bit_buffer, metadata.get())) {
        return nullptr;
      }
      break;

    default:
      // Section 6.7.1: "Decoders should ignore the entire OBU if they do
      // not understand the metadata_type." Unregistered user private
      // (6-31) and reserved types are not an error.
      break;
  }

  return metadata;
}

bool Av1MetadataParser::ParseMetadataScalability(
    BitBuffer* bit_buffer, MetadataState* metadata) noexcept {
  // metadata_scalability()
  // Section 5.8.5 ("Metadata scalability syntax").
  // scalability_mode_idc  f(8)
  if (!bit_buffer->ReadBits(8, metadata->scalability_mode_idc)) {
    return false;
  }
  if (metadata->scalability_mode_idc != kScalabilitySs) {
    return true;
  }

  // scalability_structure()
  // Section 5.8.6 ("Scalability structure syntax").
  // spatial_layers_cnt_minus_1  f(2)
  if (!bit_buffer->ReadBits(2, metadata->spatial_layers_cnt_minus_1)) {
    return false;
  }
  // spatial_layer_dimensions_present_flag  f(1)
  if (!bit_buffer->ReadBits(1,
                            metadata->spatial_layer_dimensions_present_flag)) {
    return false;
  }
  // spatial_layer_description_present_flag  f(1)
  if (!bit_buffer->ReadBits(1,
                            metadata->spatial_layer_description_present_flag)) {
    return false;
  }
  // temporal_group_description_present_flag  f(1)
  if (!bit_buffer->ReadBits(
          1, metadata->temporal_group_description_present_flag)) {
    return false;
  }
  // scalability_structure_reserved_3bits  f(3)
  if (!bit_buffer->ReadBits(3,
                            metadata->scalability_structure_reserved_3bits)) {
    return false;
  }
  uint32_t bits_tmp;
  if (metadata->spatial_layer_dimensions_present_flag) {
    for (uint32_t i = 0; i <= metadata->spatial_layers_cnt_minus_1; i++) {
      // spatial_layer_max_width[i]  f(16)
      if (!bit_buffer->ReadBits(16, bits_tmp)) {
        return false;
      }
      metadata->spatial_layer_max_width.push_back(bits_tmp);
      // spatial_layer_max_height[i]  f(16)
      if (!bit_buffer->ReadBits(16, bits_tmp)) {
        return false;
      }
      metadata->spatial_layer_max_height.push_back(bits_tmp);
    }
  }
  if (metadata->spatial_layer_description_present_flag) {
    for (uint32_t i = 0; i <= metadata->spatial_layers_cnt_minus_1; i++) {
      // spatial_layer_ref_id[i]  f(8)
      if (!bit_buffer->ReadBits(8, bits_tmp)) {
        return false;
      }
      metadata->spatial_layer_ref_id.push_back(bits_tmp);
    }
  }
  if (metadata->temporal_group_description_present_flag) {
    // temporal_group_size  f(8)
    if (!bit_buffer->ReadBits(8, metadata->temporal_group_size)) {
      return false;
    }
    for (uint32_t i = 0; i < metadata->temporal_group_size; i++) {
      // temporal_group_temporal_id[i]  f(3)
      if (!bit_buffer->ReadBits(3, bits_tmp)) {
        return false;
      }
      metadata->temporal_group_temporal_id.push_back(bits_tmp);
      // temporal_group_temporal_switching_up_point_flag[i]  f(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return false;
      }
      metadata->temporal_group_temporal_switching_up_point_flag.push_back(
          bits_tmp);
      // temporal_group_spatial_switching_up_point_flag[i]  f(1)
      if (!bit_buffer->ReadBits(1, bits_tmp)) {
        return false;
      }
      metadata->temporal_group_spatial_switching_up_point_flag.push_back(
          bits_tmp);
      // temporal_group_ref_cnt[i]  f(3)
      uint32_t ref_cnt;
      if (!bit_buffer->ReadBits(3, ref_cnt)) {
        return false;
      }
      metadata->temporal_group_ref_cnt.push_back(ref_cnt);
      std::vector<uint32_t> ref_pic_diff;
      for (uint32_t j = 0; j < ref_cnt; j++) {
        // temporal_group_ref_pic_diff[i][j]  f(8)
        if (!bit_buffer->ReadBits(8, bits_tmp)) {
          return false;
        }
        ref_pic_diff.push_back(bits_tmp);
      }
      metadata->temporal_group_ref_pic_diff.push_back(ref_pic_diff);
    }
  }
  return true;
}

bool Av1MetadataParser::ParseMetadataTimecode(
    BitBuffer* bit_buffer, MetadataState* metadata) noexcept {
  // metadata_timecode()
  // Section 5.8.7 ("Metadata timecode syntax").
  // counting_type  f(5)
  if (!bit_buffer->ReadBits(5, metadata->counting_type)) {
    return false;
  }
  // full_timestamp_flag  f(1)
  if (!bit_buffer->ReadBits(1, metadata->full_timestamp_flag)) {
    return false;
  }
  // discontinuity_flag  f(1)
  if (!bit_buffer->ReadBits(1, metadata->discontinuity_flag)) {
    return false;
  }
  // cnt_dropped_flag  f(1)
  if (!bit_buffer->ReadBits(1, metadata->cnt_dropped_flag)) {
    return false;
  }
  // n_frames  f(9)
  if (!bit_buffer->ReadBits(9, metadata->n_frames)) {
    return false;
  }
  bool read_seconds = false;
  bool read_minutes = false;
  bool read_hours = false;
  if (metadata->full_timestamp_flag) {
    read_seconds = read_minutes = read_hours = true;
  } else {
    // seconds_flag  f(1)
    if (!bit_buffer->ReadBits(1, metadata->seconds_flag)) {
      return false;
    }
  }
  if (read_seconds || metadata->seconds_flag) {
    // seconds_value  f(6)
    if (!bit_buffer->ReadBits(6, metadata->seconds_value)) {
      return false;
    }
    if (!metadata->full_timestamp_flag) {
      // minutes_flag  f(1)
      if (!bit_buffer->ReadBits(1, metadata->minutes_flag)) {
        return false;
      }
    }
  }
  if (read_minutes || metadata->minutes_flag) {
    // minutes_value  f(6)
    if (!bit_buffer->ReadBits(6, metadata->minutes_value)) {
      return false;
    }
    if (!metadata->full_timestamp_flag) {
      // hours_flag  f(1)
      if (!bit_buffer->ReadBits(1, metadata->hours_flag)) {
        return false;
      }
    }
  }
  if (read_hours || metadata->hours_flag) {
    // hours_value  f(5)
    if (!bit_buffer->ReadBits(5, metadata->hours_value)) {
      return false;
    }
  }
  // Section 6.7.7: seconds_value and minutes_value are in the range 0 to
  // 59, and hours_value in the range 0 to 23
  if (metadata->seconds_value > 59 || metadata->minutes_value > 59 ||
      metadata->hours_value > 23) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid metadata_timecode(): %" PRIu32 ":%" PRIu32 ":%" PRIu32
            "\n",
            metadata->hours_value, metadata->minutes_value,
            metadata->seconds_value);
#endif  // FPRINT_ERRORS
    return false;
  }
  // time_offset_length  f(5)
  if (!bit_buffer->ReadBits(5, metadata->time_offset_length)) {
    return false;
  }
  if (metadata->time_offset_length > 0) {
    // time_offset_value  f(time_offset_length)
    if (!bit_buffer->ReadBits(metadata->time_offset_length,
                              metadata->time_offset_value)) {
      return false;
    }
  }
  return true;
}

#ifdef FDUMP_DEFINE
void Av1MetadataParser::MetadataState::fdump(FILE* outfp,
                                             int indent_level) const {
  fprintf(outfp, "metadata_obu {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "metadata_type: %" PRIu64, metadata_type);

  switch (metadata_type) {
    case METADATA_TYPE_HDR_CLL:
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "max_cll: %" PRIu32, max_cll);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "max_fall: %" PRIu32, max_fall);
      break;

    case METADATA_TYPE_HDR_MDCV:
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "primary_chromaticity_x {");
      for (const uint32_t& v : primary_chromaticity_x) {
        fprintf(outfp, " %" PRIu32, v);
      }
      fprintf(outfp, " }");
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "primary_chromaticity_y {");
      for (const uint32_t& v : primary_chromaticity_y) {
        fprintf(outfp, " %" PRIu32, v);
      }
      fprintf(outfp, " }");
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "white_point_chromaticity_x: %" PRIu32,
              white_point_chromaticity_x);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "white_point_chromaticity_y: %" PRIu32,
              white_point_chromaticity_y);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "luminance_max: %" PRIu32, luminance_max);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "luminance_min: %" PRIu32, luminance_min);
      break;

    case METADATA_TYPE_ITUT_T35:
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "itu_t_t35_country_code: %" PRIu32,
              itu_t_t35_country_code);
      if (itu_t_t35_country_code == 0xFF) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "itu_t_t35_country_code_extension_byte: %" PRIu32,
                itu_t_t35_country_code_extension_byte);
      }
      break;

    case METADATA_TYPE_SCALABILITY:
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "scalability_mode_idc: %" PRIu32, scalability_mode_idc);
      if (scalability_mode_idc != kScalabilitySs) {
        break;
      }
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "spatial_layers_cnt_minus_1: %" PRIu32,
              spatial_layers_cnt_minus_1);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "spatial_layer_dimensions_present_flag: %" PRIu32,
              spatial_layer_dimensions_present_flag);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "spatial_layer_description_present_flag: %" PRIu32,
              spatial_layer_description_present_flag);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "temporal_group_description_present_flag: %" PRIu32,
              temporal_group_description_present_flag);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "scalability_structure_reserved_3bits: %" PRIu32,
              scalability_structure_reserved_3bits);
      if (spatial_layer_dimensions_present_flag) {
        fdump_uint32_array(outfp, indent_level, "spatial_layer_max_width",
                           spatial_layer_max_width.data(),
                           spatial_layer_max_width.size());
        fdump_uint32_array(outfp, indent_level, "spatial_layer_max_height",
                           spatial_layer_max_height.data(),
                           spatial_layer_max_height.size());
      }
      if (spatial_layer_description_present_flag) {
        fdump_uint32_array(outfp, indent_level, "spatial_layer_ref_id",
                           spatial_layer_ref_id.data(),
                           spatial_layer_ref_id.size());
      }
      if (temporal_group_description_present_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "temporal_group_size: %" PRIu32, temporal_group_size);
        if (temporal_group_size > 0) {
          fdump_uint32_array(outfp, indent_level, "temporal_group_temporal_id",
                             temporal_group_temporal_id.data(),
                             temporal_group_temporal_id.size());
          fdump_uint32_array(
              outfp, indent_level,
              "temporal_group_temporal_switching_up_point_flag",
              temporal_group_temporal_switching_up_point_flag.data(),
              temporal_group_temporal_switching_up_point_flag.size());
          fdump_uint32_array(
              outfp, indent_level,
              "temporal_group_spatial_switching_up_point_flag",
              temporal_group_spatial_switching_up_point_flag.data(),
              temporal_group_spatial_switching_up_point_flag.size());
          fdump_uint32_array(outfp, indent_level, "temporal_group_ref_cnt",
                             temporal_group_ref_cnt.data(),
                             temporal_group_ref_cnt.size());
        }
        for (size_t i = 0; i < temporal_group_ref_pic_diff.size(); i++) {
          if (temporal_group_ref_pic_diff[i].empty()) {
            continue;
          }
          char name[64];
          snprintf(name, sizeof(name), "temporal_group_ref_pic_diff[%zu]", i);
          fdump_uint32_array(outfp, indent_level, name,
                             temporal_group_ref_pic_diff[i].data(),
                             temporal_group_ref_pic_diff[i].size());
        }
      }
      break;

    case METADATA_TYPE_TIMECODE:
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "counting_type: %" PRIu32, counting_type);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "full_timestamp_flag: %" PRIu32, full_timestamp_flag);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "discontinuity_flag: %" PRIu32, discontinuity_flag);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "cnt_dropped_flag: %" PRIu32, cnt_dropped_flag);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "n_frames: %" PRIu32, n_frames);
      if (!full_timestamp_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "seconds_flag: %" PRIu32, seconds_flag);
      }
      if (full_timestamp_flag || seconds_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "seconds_value: %" PRIu32, seconds_value);
        if (!full_timestamp_flag) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "minutes_flag: %" PRIu32, minutes_flag);
        }
      }
      if (full_timestamp_flag || minutes_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "minutes_value: %" PRIu32, minutes_value);
        if (!full_timestamp_flag) {
          fdump_indent_level(outfp, indent_level);
          fprintf(outfp, "hours_flag: %" PRIu32, hours_flag);
        }
      }
      if (full_timestamp_flag || hours_flag) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "hours_value: %" PRIu32, hours_value);
      }
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "time_offset_length: %" PRIu32, time_offset_length);
      if (time_offset_length > 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "time_offset_value: %" PRIu32, time_offset_value);
      }
      break;

    default:
      break;
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
