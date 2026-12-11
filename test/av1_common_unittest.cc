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

}  // namespace av1obu
