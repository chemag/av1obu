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

Tiny AV1 streams (up to 10 frames of 176x144 `testsrc`) used to get the byte
buffers in the unit tests. Run `make` to regenerate them (needs ffmpeg with
libaom, aomenc, and SvtAv1EncApp).

| File                      | Encoder      | Contents                                                                      |
|---------------------------|--------------|-------------------------------------------------------------------------------|
| `av1.420.8bit.ivf`        | libaom       | 8-bit 4:2:0, no color info                                                    |
| `av1.420.8bit.bt709.ivf`  | libaom       | 8-bit 4:2:0, BT.709                                                           |
| `av1.420.8bit.bt709.obu`  | libaom       | same, low-overhead format                                                     |
| `av1.420.10bit.ivf`       | libaom       | 10-bit 4:2:0, BT.2020 PQ                                                      |
| `av1.420.10bit.av1c`      | ffmpeg mp4   | `av1C` payload of the above                                                   |
| `av1.444.8bit.ivf`        | libaom       | profile 1, 8-bit 4:4:4                                                        |
| `av1.mono.8bit.ivf`       | aomenc       | monochrome                                                                    |
| `av1.timing.ivf`          | aomenc       | timing info plus decoder model                                                |
| `av1.hdr10.svt.ivf`       | SVT-AV1      | HDR10 CLL and MDCV metadata OBUs                                              |
| `av1.superres.ivf`        | aomenc       | superres, loop restoration                                                    |
| `av1.tiles.er.ivf`        | aomenc       | 2x2 tiles, 2 tile groups, error resilient, frame ids, redundant frame headers |
| `av1.resize.ivf`          | aomenc       | frame size override, render size, size from refs                              |
| `av1.sframe.ivf`          | aomenc       | switch frames                                                                 |
| `av1.aq.ivf`              | aomenc       | segmentation                                                                  |
| `av1.shortsig.ivf`        | aomenc       | frame refs short signaling (rtc)                                              |
| `av1.globalmotion.ivf`    | aomenc       | global motion (scrolling testsrc2)                                            |
| `av1.screen.ivf`          | aomenc       | screen content, intra block copy                                              |
| `av1.sb128.ivf`           | aomenc       | 128x128 superblocks, lr, qmatrix, delta q                                     |
| `av1.lossless.ivf`        | aomenc       | lossless (CodedLossless)                                                      |
| `av1.frameparallel.ivf`   | aomenc       | no frame end CDF update                                                       |
| `av1.chromadeltaq.ivf`    | aomenc       | chroma delta q                                                                |
| `av1.filmgrain.ivf`       | aomenc       | film grain (test vector 1)                                                    |
| `av1.filmgrain.svt.ivf`   | SVT-AV1      | film grain                                                                    |
| `av1.filmgrain.table.ivf` | aomenc       | film grain from a table, update_grain 0 (av1.filmgrain.table.txt)             |
| `av1.metadata.ivf`        | ivf_utils.py | scalability and timecode metadata OBUs                                        |
| `av1.lst.ivf`             | libaom lf    | large scale tile, tile list OBU                                               |

Each `.ivf.bsf` file is the `ffmpeg -bsf:v trace_headers` dump of the
matching stream, used as the reference when writing the unit tests.

`ivf_utils.py` builds the metadata OBUs that no encoder writes (scalability
and timecode), fixes the IVF frame rate of the libaom lightfield examples
output, and extracts the bits of a syntax structure that starts in the middle
of an OBU (re-packed from bit 0), which is how the unit tests for the frame
header sub-structures get their buffers. `av1.lst.ivf` needs the libaom
examples (`AOM_EXAMPLES`, default `~/proj/aom/build/examples`).
