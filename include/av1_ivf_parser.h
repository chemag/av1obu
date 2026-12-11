/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace av1obu {

// A class for parsing out an IVF file: a 32-byte file header followed by
// frames, each with a 12-byte frame header (frame size and timestamp).
// IVF is the simple container used by libaom, libvpx, and others to store
// AV1 (and VP8/VP9) streams. Each AV1 IVF frame is one temporal unit, in
// the low-overhead bitstream format (Section 5.2 of the AV1 spec).
class Av1IvfParser {
 public:
  const static size_t kIvfFileHeaderSize = 32;
  const static size_t kIvfFrameHeaderSize = 12;

  struct IvfFrameState {
    // offset of the frame data (after the frame header) in the file
    size_t offset = 0;
    uint32_t frame_size = 0;
    uint64_t pts = 0;
  };

  // The parsed state of the IVF file.
  struct IvfState {
    IvfState() = default;
    ~IvfState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    IvfState(const IvfState&) = delete;
    IvfState(IvfState&&) = delete;
    IvfState& operator=(const IvfState&) = delete;
    IvfState& operator=(IvfState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // file header
    std::string signature;
    uint32_t version = 0;
    uint32_t header_size = 0;
    std::string fourcc;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t timebase_denominator = 0;
    uint32_t timebase_numerator = 0;
    uint32_t num_frames = 0;
    // frames
    std::vector<IvfFrameState> frames;
  };

  // Returns true if the buffer starts with an IVF signature ("DKIF").
  static bool IsIvf(const uint8_t* data, size_t length) noexcept;

  // Parse the IVF file from the supplied buffer. A truncated last frame is
  // dropped.
  static std::unique_ptr<IvfState> ParseIvf(const uint8_t* data,
                                            size_t length) noexcept;
};

}  // namespace av1obu
