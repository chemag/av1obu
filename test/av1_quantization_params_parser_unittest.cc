/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_quantization_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1QuantizationParamsParserTest : public ::testing::Test {
 public:
  Av1QuantizationParamsParserTest() {}
  ~Av1QuantizationParamsParserTest() override {}
};

TEST_F(Av1QuantizationParamsParserTest, TestSampleChromaDeltaQ) {
  // quantization_params() of a key frame with coded chroma delta q values:
  // bits 45-71 of the first frame OBU of media/av1.chromadeltaq.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x7b, 0x41, 0x41, 0x00};

  // fuzzer::conv: begin
  auto quantization_params =
      Av1QuantizationParamsParser::ParseQuantizationParams(
          buffer, arraysize(buffer), /* NumPlanes */ 3,
          /* separate_uv_delta_q */ 0);
  // fuzzer::conv: end

  ASSERT_TRUE(quantization_params != nullptr);

  EXPECT_EQ(123, quantization_params->base_q_idx);
  EXPECT_EQ(0, quantization_params->delta_coded_y_dc);
  EXPECT_EQ(1, quantization_params->delta_coded_u_dc);
  EXPECT_EQ(2, quantization_params->delta_q_u_dc);
  EXPECT_EQ(1, quantization_params->delta_coded_u_ac);
  EXPECT_EQ(2, quantization_params->delta_q_u_ac);
  EXPECT_EQ(0, quantization_params->diff_uv_delta);
  EXPECT_EQ(0, quantization_params->using_qmatrix);
  EXPECT_EQ(0, quantization_params->DeltaQYDc);
  EXPECT_EQ(2, quantization_params->DeltaQUDc);
  EXPECT_EQ(2, quantization_params->DeltaQUAc);
  // no diff_uv_delta: the V deltas copy the U ones
  EXPECT_EQ(2, quantization_params->DeltaQVDc);
  EXPECT_EQ(2, quantization_params->DeltaQVAc);
}

TEST_F(Av1QuantizationParamsParserTest, TestSampleQmatrix) {
  // quantization_params() of a key frame using quantizer matrices: bits
  // 45-64 of the first frame OBU of media/av1.sb128.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x6a, 0x17, 0x70};

  // fuzzer::conv: begin
  auto quantization_params =
      Av1QuantizationParamsParser::ParseQuantizationParams(
          buffer, arraysize(buffer), /* NumPlanes */ 3,
          /* separate_uv_delta_q */ 0);
  // fuzzer::conv: end

  ASSERT_TRUE(quantization_params != nullptr);

  EXPECT_EQ(106, quantization_params->base_q_idx);
  EXPECT_EQ(0, quantization_params->delta_coded_y_dc);
  EXPECT_EQ(0, quantization_params->delta_coded_u_dc);
  EXPECT_EQ(0, quantization_params->delta_coded_u_ac);
  EXPECT_EQ(1, quantization_params->using_qmatrix);
  EXPECT_EQ(7, quantization_params->qm_y);
  EXPECT_EQ(7, quantization_params->qm_u);
  // no separate_uv_delta_q: qm_v is qm_u
  EXPECT_EQ(7, quantization_params->qm_v);
}

TEST_F(Av1QuantizationParamsParserTest, TestMonochrome) {
  // built from the spec syntax: base_q_idx = 1, DeltaQYDc = -3, and no
  // chroma deltas (NumPlanes = 1)
  const uint8_t buffer[] = {0x01, 0xfd, 0x00};
  auto quantization_params =
      Av1QuantizationParamsParser::ParseQuantizationParams(
          buffer, arraysize(buffer), 1, 0);
  ASSERT_TRUE(quantization_params != nullptr);
  EXPECT_EQ(1, quantization_params->base_q_idx);
  EXPECT_EQ(1, quantization_params->delta_coded_y_dc);
  EXPECT_EQ(-3, quantization_params->DeltaQYDc);
  EXPECT_EQ(0, quantization_params->DeltaQUDc);
  EXPECT_EQ(0, quantization_params->DeltaQVAc);
  EXPECT_EQ(0, quantization_params->using_qmatrix);
}

TEST_F(Av1QuantizationParamsParserTest, TestSeparateUvDeltaQ) {
  // built from the spec syntax (no stream in media/ sets
  // separate_uv_delta_q): base_q_idx = 16, diff_uv_delta = 1,
  // DeltaQVDc = 1, using_qmatrix = 1, qm_y = 15, qm_u = 1, qm_v = 2
  const uint8_t buffer[] = {0x10, 0x48, 0x17, 0xc4, 0x80};
  auto quantization_params =
      Av1QuantizationParamsParser::ParseQuantizationParams(
          buffer, arraysize(buffer), 3, 1);
  ASSERT_TRUE(quantization_params != nullptr);
  EXPECT_EQ(16, quantization_params->base_q_idx);
  EXPECT_EQ(1, quantization_params->diff_uv_delta);
  EXPECT_EQ(0, quantization_params->DeltaQUDc);
  EXPECT_EQ(0, quantization_params->DeltaQUAc);
  EXPECT_EQ(1, quantization_params->delta_coded_v_dc);
  EXPECT_EQ(1, quantization_params->DeltaQVDc);
  EXPECT_EQ(0, quantization_params->DeltaQVAc);
  EXPECT_EQ(15, quantization_params->qm_y);
  EXPECT_EQ(1, quantization_params->qm_u);
  EXPECT_EQ(2, quantization_params->qm_v);
}

TEST_F(Av1QuantizationParamsParserTest, TestTruncated) {
  const uint8_t buffer[] = {0x7b, 0x41};
  EXPECT_TRUE(Av1QuantizationParamsParser::ParseQuantizationParams(
                  buffer, arraysize(buffer), 3, 0) == nullptr);
}

}  // namespace av1obu
