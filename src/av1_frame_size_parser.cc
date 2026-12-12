/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_frame_size_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_sequence_header_parser.h"

namespace av1obu {

// Parse frame_size() and render_size() from the supplied buffer.
std::unique_ptr<Av1FrameSizeParser::FrameSizeState>
Av1FrameSizeParser::ParseFrameSize(
    const uint8_t* data, size_t length,
    const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
    uint32_t frame_size_override_flag) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseFrameSize(&bit_buffer, sequence_header, frame_size_override_flag);
}

std::unique_ptr<Av1FrameSizeParser::FrameSizeState>
Av1FrameSizeParser::ParseFrameSize(
    BitBuffer* bit_buffer,
    const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
    uint32_t frame_size_override_flag) noexcept {
  if (sequence_header == nullptr) {
    return nullptr;
  }
  auto frame_size = std::make_unique<FrameSizeState>();
  frame_size->frame_size_override_flag = frame_size_override_flag;
  frame_size->enable_superres = sequence_header->enable_superres;

  // frame_size()
  if (!ParseFrameSizeOnly(bit_buffer, sequence_header, frame_size.get())) {
    return nullptr;
  }
  // render_size()
  if (!ParseRenderSize(bit_buffer, frame_size.get())) {
    return nullptr;
  }
  return frame_size;
}

// Parse frame_size_with_refs() from the supplied buffer.
std::unique_ptr<Av1FrameSizeParser::FrameSizeState>
Av1FrameSizeParser::ParseFrameSizeWithRefs(
    const uint8_t* data, size_t length,
    const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
    uint32_t frame_size_override_flag,
    const std::vector<uint32_t>& ref_frame_idx,
    const Av1BitstreamParserState* bitstream_parser_state) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseFrameSizeWithRefs(&bit_buffer, sequence_header,
                                frame_size_override_flag, ref_frame_idx,
                                bitstream_parser_state);
}

std::unique_ptr<Av1FrameSizeParser::FrameSizeState>
Av1FrameSizeParser::ParseFrameSizeWithRefs(
    BitBuffer* bit_buffer,
    const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
    uint32_t frame_size_override_flag,
    const std::vector<uint32_t>& ref_frame_idx,
    const Av1BitstreamParserState* bitstream_parser_state) noexcept {
  if (sequence_header == nullptr || bitstream_parser_state == nullptr ||
      ref_frame_idx.size() != kRefsPerFrame) {
    return nullptr;
  }

  // AV1 frame_size_with_refs() parser.
  // Section 5.9.7 ("Frame size with refs syntax") of the AV1 spec.
  auto frame_size = std::make_unique<FrameSizeState>();
  frame_size->frame_size_override_flag = frame_size_override_flag;
  frame_size->enable_superres = sequence_header->enable_superres;
  frame_size->with_refs = true;

  for (uint32_t i = 0; i < kRefsPerFrame; i++) {
    // found_ref  f(1)
    uint32_t found_ref;
    if (!bit_buffer->ReadBits(1, found_ref)) {
      return nullptr;
    }
    frame_size->found_ref.push_back(found_ref);
    if (found_ref == 1) {
      uint32_t idx = ref_frame_idx[i];
      if (idx >= kNumRefFrames || !bitstream_parser_state->RefValid[idx]) {
        // Section 6.8.2: "It is a requirement of bitstream conformance
        // that RefValid[ ref_frame_idx[ i ] ] is equal to 1". The size
        // cannot be known without the reference frame.
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "error: frame_size_with_refs() refers to an invalid "
                "reference frame (ref_frame_idx[%" PRIu32 "] = %" PRIu32 ")\n",
                i, idx);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      frame_size->UpscaledWidth = bitstream_parser_state->RefUpscaledWidth[idx];
      frame_size->FrameWidth = frame_size->UpscaledWidth;
      frame_size->FrameHeight = bitstream_parser_state->RefFrameHeight[idx];
      frame_size->RenderWidth = bitstream_parser_state->RefRenderWidth[idx];
      frame_size->RenderHeight = bitstream_parser_state->RefRenderHeight[idx];
      break;
    }
  }

  if (!frame_size->IsFoundRef()) {
    // frame_size()
    if (!ParseFrameSizeOnly(bit_buffer, sequence_header, frame_size.get())) {
      return nullptr;
    }
    // render_size()
    if (!ParseRenderSize(bit_buffer, frame_size.get())) {
      return nullptr;
    }
  } else {
    // superres_params()
    if (!ParseSuperresParams(bit_buffer, frame_size.get())) {
      return nullptr;
    }
    // compute_image_size()
    ComputeImageSize(frame_size.get());
  }
  return frame_size;
}

bool Av1FrameSizeParser::ParseFrameSizeOnly(
    BitBuffer* bit_buffer,
    const Av1SequenceHeaderParser::SequenceHeaderState* sequence_header,
    FrameSizeState* frame_size) noexcept {
  // AV1 frame_size() parser.
  // Section 5.9.5 ("Frame size syntax") of the AV1 spec.
  if (frame_size->frame_size_override_flag) {
    // frame_width_minus_1  f(n)
    if (!bit_buffer->ReadBits(sequence_header->frame_width_bits_minus_1 + 1,
                              frame_size->frame_width_minus_1)) {
      return false;
    }
    // frame_height_minus_1  f(n)
    if (!bit_buffer->ReadBits(sequence_header->frame_height_bits_minus_1 + 1,
                              frame_size->frame_height_minus_1)) {
      return false;
    }
    // Section 6.8.4: "It is a requirement of bitstream conformance that
    // frame_width_minus_1 is less than or equal to max_frame_width_minus_1"
    // (and the same for the height)
    if (frame_size->frame_width_minus_1 >
            sequence_header->max_frame_width_minus_1 ||
        frame_size->frame_height_minus_1 >
            sequence_header->max_frame_height_minus_1) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid frame size: %" PRIu32 "x%" PRIu32 "\n",
              frame_size->frame_width_minus_1 + 1,
              frame_size->frame_height_minus_1 + 1);
#endif  // FPRINT_ERRORS
      return false;
    }
  } else {
    frame_size->frame_width_minus_1 = sequence_header->max_frame_width_minus_1;
    frame_size->frame_height_minus_1 =
        sequence_header->max_frame_height_minus_1;
  }
  frame_size->FrameWidth = frame_size->frame_width_minus_1 + 1;
  frame_size->FrameHeight = frame_size->frame_height_minus_1 + 1;

  // superres_params()
  if (!ParseSuperresParams(bit_buffer, frame_size)) {
    return false;
  }
  // compute_image_size()
  ComputeImageSize(frame_size);
  return true;
}

bool Av1FrameSizeParser::ParseSuperresParams(
    BitBuffer* bit_buffer, FrameSizeState* frame_size) noexcept {
  // AV1 superres_params() parser.
  // Section 5.9.8 ("Superres params syntax") of the AV1 spec.
  if (frame_size->enable_superres) {
    // use_superres  f(1)
    if (!bit_buffer->ReadBits(1, frame_size->use_superres)) {
      return false;
    }
  } else {
    frame_size->use_superres = 0;
  }
  if (frame_size->use_superres) {
    // coded_denom  f(SUPERRES_DENOM_BITS)
    if (!bit_buffer->ReadBits(kSuperresDenomBits, frame_size->coded_denom)) {
      return false;
    }
    frame_size->SuperresDenom = frame_size->coded_denom + kSuperresDenomMin;
  } else {
    frame_size->SuperresDenom = kSuperresNum;
  }
  frame_size->UpscaledWidth = frame_size->FrameWidth;
  frame_size->FrameWidth = (frame_size->UpscaledWidth * kSuperresNum +
                            (frame_size->SuperresDenom / 2)) /
                           frame_size->SuperresDenom;
  return true;
}

void Av1FrameSizeParser::ComputeImageSize(FrameSizeState* frame_size) noexcept {
  // Section 5.9.9 ("Compute image size function").
  frame_size->MiCols = 2 * ((frame_size->FrameWidth + 7) >> 3U);
  frame_size->MiRows = 2 * ((frame_size->FrameHeight + 7) >> 3U);
}

bool Av1FrameSizeParser::ParseRenderSize(BitBuffer* bit_buffer,
                                         FrameSizeState* frame_size) noexcept {
  // AV1 render_size() parser.
  // Section 5.9.6 ("Render size syntax") of the AV1 spec.
  // render_and_frame_size_different  f(1)
  if (!bit_buffer->ReadBits(1, frame_size->render_and_frame_size_different)) {
    return false;
  }
  if (frame_size->render_and_frame_size_different == 1) {
    // render_width_minus_1  f(16)
    if (!bit_buffer->ReadBits(16, frame_size->render_width_minus_1)) {
      return false;
    }
    // render_height_minus_1  f(16)
    if (!bit_buffer->ReadBits(16, frame_size->render_height_minus_1)) {
      return false;
    }
    frame_size->RenderWidth = frame_size->render_width_minus_1 + 1;
    frame_size->RenderHeight = frame_size->render_height_minus_1 + 1;
  } else {
    frame_size->RenderWidth = frame_size->UpscaledWidth;
    frame_size->RenderHeight = frame_size->FrameHeight;
  }
  return true;
}

#ifdef FDUMP_DEFINE
void Av1FrameSizeParser::FrameSizeState::fdump(FILE* outfp,
                                               int indent_level) const {
  fprintf(outfp, "frame_size {");
  indent_level = indent_level_incr(indent_level);

  if (with_refs) {
    fdump_uint32_array(outfp, indent_level, "found_ref", found_ref.data(),
                       found_ref.size());
  }

  bool found = IsFoundRef();
  if (!found && frame_size_override_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_width_minus_1: %" PRIu32, frame_width_minus_1);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_height_minus_1: %" PRIu32, frame_height_minus_1);
  }

  if (enable_superres) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "use_superres: %" PRIu32, use_superres);
    if (use_superres) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "coded_denom: %" PRIu32, coded_denom);
    }
  }

  if (!found) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "render_and_frame_size_different: %" PRIu32,
            render_and_frame_size_different);
    if (render_and_frame_size_different) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "render_width_minus_1: %" PRIu32, render_width_minus_1);
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "render_height_minus_1: %" PRIu32, render_height_minus_1);
    }
  }

  // derived values
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "UpscaledWidth: %" PRIu32, UpscaledWidth);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "FrameWidth: %" PRIu32, FrameWidth);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "FrameHeight: %" PRIu32, FrameHeight);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "RenderWidth: %" PRIu32, RenderWidth);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "RenderHeight: %" PRIu32, RenderHeight);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
