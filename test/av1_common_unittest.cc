/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_common.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"

namespace av1obu {

class Av1CommonTest : public ::testing::Test {
 public:
  Av1CommonTest() {}
  ~Av1CommonTest() override {}
};

TEST_F(Av1CommonTest, TestReadLeb128) {
  // single byte
  {
    const uint8_t buffer[] = {0x00};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint64_t value = 0;
    EXPECT_TRUE(ReadLeb128(&bit_buffer, value));
    EXPECT_EQ(0, value);
  }
  // 150 = 0x96 0x01 (example from the leb128 literature)
  {
    const uint8_t buffer[] = {0x96, 0x01};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint64_t value = 0;
    EXPECT_TRUE(ReadLeb128(&bit_buffer, value));
    EXPECT_EQ(150, value);
    EXPECT_EQ(0, bit_buffer.RemainingBitCount());
  }
  // 985 = 0xd9 0x07 (an obu_size from a real stream)
  {
    const uint8_t buffer[] = {0xd9, 0x07, 0xff};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint64_t value = 0;
    EXPECT_TRUE(ReadLeb128(&bit_buffer, value));
    EXPECT_EQ(985, value);
    EXPECT_EQ(8, bit_buffer.RemainingBitCount());
  }
  // 2^32 - 1: the largest valid value
  {
    const uint8_t buffer[] = {0xff, 0xff, 0xff, 0xff, 0x0f};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint64_t value = 0;
    EXPECT_TRUE(ReadLeb128(&bit_buffer, value));
    EXPECT_EQ(0xffffffff, value);
  }
  // 2^32: too large
  {
    const uint8_t buffer[] = {0x80, 0x80, 0x80, 0x80, 0x10};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint64_t value = 0;
    EXPECT_FALSE(ReadLeb128(&bit_buffer, value));
  }
  // 8 bytes, all with the continuation bit set
  {
    const uint8_t buffer[] = {0x80, 0x80, 0x80, 0x80, 0x80,
                              0x80, 0x80, 0x80, 0x00};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint64_t value = 0;
    EXPECT_FALSE(ReadLeb128(&bit_buffer, value));
  }
  // truncated
  {
    const uint8_t buffer[] = {0x80};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint64_t value = 0;
    EXPECT_FALSE(ReadLeb128(&bit_buffer, value));
  }
}

TEST_F(Av1CommonTest, TestReadUvlc) {
  // bits: 1 | 010 | 011 | 00100 | 0001000 -> 0, 1, 2, 3, 7
  const uint8_t buffer[] = {0xa6, 0x41, 0x00};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  uint32_t value = 0;
  EXPECT_TRUE(ReadUvlc(&bit_buffer, value));
  EXPECT_EQ(0, value);
  EXPECT_TRUE(ReadUvlc(&bit_buffer, value));
  EXPECT_EQ(1, value);
  EXPECT_TRUE(ReadUvlc(&bit_buffer, value));
  EXPECT_EQ(2, value);
  EXPECT_TRUE(ReadUvlc(&bit_buffer, value));
  EXPECT_EQ(3, value);
  EXPECT_TRUE(ReadUvlc(&bit_buffer, value));
  EXPECT_EQ(7, value);
  // only zeros left
  EXPECT_FALSE(ReadUvlc(&bit_buffer, value));
}

TEST_F(Av1CommonTest, TestToString) {
  EXPECT_EQ("OBU_SEQUENCE_HEADER", ObuTypeToString(OBU_SEQUENCE_HEADER));
  EXPECT_EQ("OBU_FRAME", ObuTypeToString(OBU_FRAME));
  EXPECT_EQ("OBU_RESERVED", ObuTypeToString(9));
  EXPECT_EQ("KEY_FRAME", FrameTypeToString(KEY_FRAME));
  EXPECT_EQ("SWITCH_FRAME", FrameTypeToString(SWITCH_FRAME));
  EXPECT_EQ("METADATA_TYPE_HDR_CLL",
            MetadataTypeToString(METADATA_TYPE_HDR_CLL));
  EXPECT_EQ("Main", SeqProfileToString(0));
  EXPECT_EQ("Professional", SeqProfileToString(2));
  EXPECT_EQ("2.0", SeqLevelIdxToString(0));
  EXPECT_EQ("4.1", SeqLevelIdxToString(9));
  EXPECT_EQ("7.3", SeqLevelIdxToString(23));
  EXPECT_EQ("reserved", SeqLevelIdxToString(24));
  EXPECT_EQ("max", SeqLevelIdxToString(31));
}

TEST_F(Av1CommonTest, TestReadF) {
  const uint8_t buffer[] = {0xa5};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  uint32_t value = 1;
  // f(0) reads nothing
  EXPECT_TRUE(ReadF(&bit_buffer, 0, value));
  EXPECT_EQ(0, value);
  EXPECT_EQ(8, bit_buffer.RemainingBitCount());
  EXPECT_TRUE(ReadF(&bit_buffer, 3, value));
  EXPECT_EQ(5, value);
  EXPECT_TRUE(ReadF(&bit_buffer, 5, value));
  EXPECT_EQ(5, value);
  EXPECT_FALSE(ReadF(&bit_buffer, 1, value));
}

TEST_F(Av1CommonTest, TestReadSu) {
  // su(7): 0000011 (3) | 1111101 (-3) | 1000000 (-64) | 0111111 (63)
  const uint8_t buffer[] = {0x07, 0xf6, 0x03, 0xf0};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  int32_t value = 0;
  EXPECT_TRUE(ReadSu(&bit_buffer, 7, value));
  EXPECT_EQ(3, value);
  EXPECT_TRUE(ReadSu(&bit_buffer, 7, value));
  EXPECT_EQ(-3, value);
  EXPECT_TRUE(ReadSu(&bit_buffer, 7, value));
  EXPECT_EQ(-64, value);
  EXPECT_TRUE(ReadSu(&bit_buffer, 7, value));
  EXPECT_EQ(63, value);
  EXPECT_FALSE(ReadSu(&bit_buffer, 7, value));
}

TEST_F(Av1CommonTest, TestReadNs) {
  // ns(1): no bits, always 0
  {
    const uint8_t buffer[] = {0xff};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint32_t value = 1;
    EXPECT_TRUE(ReadNs(&bit_buffer, 1, value));
    EXPECT_EQ(0, value);
    EXPECT_EQ(8, bit_buffer.RemainingBitCount());
  }
  // ns(5): w = 3, m = 3: 00 (0) | 10 (2) | 110 (3) | 111 (4)
  {
    const uint8_t buffer[] = {0x2d, 0xc0};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint32_t value = 0;
    EXPECT_TRUE(ReadNs(&bit_buffer, 5, value));
    EXPECT_EQ(0, value);
    EXPECT_TRUE(ReadNs(&bit_buffer, 5, value));
    EXPECT_EQ(2, value);
    EXPECT_TRUE(ReadNs(&bit_buffer, 5, value));
    EXPECT_EQ(3, value);
    EXPECT_TRUE(ReadNs(&bit_buffer, 5, value));
    EXPECT_EQ(4, value);
  }
  // ns(4): a power of 2 is a plain f(2)
  {
    const uint8_t buffer[] = {0xe4};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint32_t value = 0;
    EXPECT_TRUE(ReadNs(&bit_buffer, 4, value));
    EXPECT_EQ(3, value);
    EXPECT_TRUE(ReadNs(&bit_buffer, 4, value));
    EXPECT_EQ(2, value);
  }
  // ns(0) is invalid
  {
    const uint8_t buffer[] = {0x00};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint32_t value = 0;
    EXPECT_FALSE(ReadNs(&bit_buffer, 0, value));
  }
}

TEST_F(Av1CommonTest, TestReadLe) {
  const uint8_t buffer[] = {0x34, 0x12, 0x01, 0x02, 0x03};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  uint64_t value = 0;
  EXPECT_TRUE(ReadLe(&bit_buffer, 2, value));
  EXPECT_EQ(0x1234, value);
  EXPECT_TRUE(ReadLe(&bit_buffer, 3, value));
  EXPECT_EQ(0x030201, value);
  EXPECT_FALSE(ReadLe(&bit_buffer, 1, value));
}

TEST_F(Av1CommonTest, TestLog2) {
  EXPECT_EQ(0, FloorLog2(1));
  EXPECT_EQ(1, FloorLog2(3));
  EXPECT_EQ(2, FloorLog2(4));
  EXPECT_EQ(31, FloorLog2(0xffffffff));
  // tile_log2(blkSize, target): smallest k such that blkSize << k >= target
  EXPECT_EQ(0, TileLog2(1, 1));
  EXPECT_EQ(2, TileLog2(1, 3));
  EXPECT_EQ(2, TileLog2(1, 4));
  EXPECT_EQ(0, TileLog2(64, 3));
  EXPECT_EQ(1, TileLog2(16, 17));
  EXPECT_EQ(0, TileLog2(1, 0));
}

TEST_F(Av1CommonTest, TestByteAlignment) {
  // 3 bits read, then 5 zero bits
  {
    const uint8_t buffer[] = {0xa0, 0xff};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint32_t value;
    EXPECT_TRUE(bit_buffer.ReadBits(3, value));
    EXPECT_TRUE(byte_alignment(&bit_buffer));
    EXPECT_EQ(8, bit_buffer.RemainingBitCount());
    // already aligned: reads nothing
    EXPECT_TRUE(byte_alignment(&bit_buffer));
    EXPECT_EQ(8, bit_buffer.RemainingBitCount());
  }
  // a non-zero bit
  {
    const uint8_t buffer[] = {0xa1};
    BitBuffer bit_buffer(buffer, arraysize(buffer));
    uint32_t value;
    EXPECT_TRUE(bit_buffer.ReadBits(3, value));
    EXPECT_FALSE(byte_alignment(&bit_buffer));
  }
}

TEST_F(Av1CommonTest, TestDefaults) {
  GmParamsArray gm_params = GetDefaultGmParams();
  EXPECT_THAT(gm_params[LAST_FRAME],
              ::testing::ElementsAreArray({0, 0, 1 << 16, 0, 0, 1 << 16}));
  EXPECT_THAT(gm_params[ALTREF_FRAME],
              ::testing::ElementsAreArray({0, 0, 1 << 16, 0, 0, 1 << 16}));
  EXPECT_THAT(GetDefaultLoopFilterRefDeltas(),
              ::testing::ElementsAreArray({1, 0, 0, 0, -1, 0, -1, -1}));
}

class Av1CommonBitBufferTest : public ::testing::Test {
 public:
  Av1CommonBitBufferTest() {}
  ~Av1CommonBitBufferTest() override {}
};

TEST_F(Av1CommonBitBufferTest, TestReadExponentialGolombRewindsOnFailure) {
  // 40 leading zero bits, so zero_bit_count reaches 40 and the value would
  // be 41 bits wide, past the 32 bit cap, and the read fails. Counting
  // those zeros consumed them, so the failure path has to rewind: a caller
  // that tries a different syntax element after a failed read must see
  // the bit buffer where it left it.
  //
  // Note this only discriminates in a build with NDEBUG defined. The
  // rewind used to sit inside RTC_CHECK(), which is assert(), so it did
  // run in a debug build and did not in a release one.
  const uint8_t buffer[] = {0x00, 0x00, 0x00, 0x00, 0x00};
  BitBuffer bit_buffer(buffer, sizeof(buffer));

  size_t byte_offset = 0;
  size_t bit_offset = 0;
  bit_buffer.GetCurrentOffset(&byte_offset, &bit_offset);
  EXPECT_EQ(0, byte_offset);
  EXPECT_EQ(0, bit_offset);

  uint32_t val = 0;
  EXPECT_FALSE(bit_buffer.ReadExponentialGolomb(val));

  bit_buffer.GetCurrentOffset(&byte_offset, &bit_offset);
  EXPECT_EQ(0, byte_offset);
  EXPECT_EQ(0, bit_offset);
}

}  // namespace av1obu
