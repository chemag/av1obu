---
type: readme
title: "av1obu test media"
description: "Small AV1 test streams used by the av1obu unit tests and
  fuzzing corpus, and how to regenerate them."
tags: [av1, test-media]
author: "Chema Gonzalez"
generated_by: "Metamate"
date: "2026-12-11"
---


# Summary

Tiny AV1 streams (10 frames of 176x144 `testsrc`) used to get the byte
buffers in the unit tests. Run `make` to regenerate them (needs ffmpeg with
libaom, aomenc, and SvtAv1EncApp).

| File                     | Encoder    | Contents                         |
|--------------------------|------------|----------------------------------|
| `av1.420.8bit.ivf`       | libaom     | 8-bit 4:2:0, no color info       |
| `av1.420.8bit.bt709.ivf` | libaom     | 8-bit 4:2:0, BT.709              |
| `av1.420.8bit.bt709.obu` | libaom     | same, low-overhead format        |
| `av1.420.10bit.ivf`      | libaom     | 10-bit 4:2:0, BT.2020 PQ         |
| `av1.420.10bit.av1c`     | ffmpeg mp4 | `av1C` payload of the above      |
| `av1.444.8bit.ivf`       | libaom     | profile 1, 8-bit 4:4:4           |
| `av1.mono.8bit.ivf`      | aomenc     | monochrome                       |
| `av1.timing.ivf`         | aomenc     | timing info plus decoder model   |
| `av1.hdr10.svt.ivf`      | SVT-AV1    | HDR10 CLL and MDCV metadata OBUs |

Each `.ivf.bsf` file is the `ffmpeg -bsf:v trace_headers` dump of the
matching stream, used as the reference when writing the unit tests.
