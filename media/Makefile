# Small AV1 test streams (IVF and low-overhead OBU format).
#
# All the streams are up to 10 frames of (at most) 176x144 testsrc. They are
# kept tiny on purpose: their bytes feed the unit tests and the fuzzing
# corpus.

SRC = -f lavfi -i testsrc=size=176x144:rate=30 -frames:v 10
AOM = -c:v libaom-av1 -cpu-used 8 -crf 40 -g 5

# raw y4m source, for the encoders other than ffmpeg's libaom
Y4M = ffmpeg -loglevel error -y $(SRC) -pix_fmt yuv420p -f yuv4mpegpipe -
AOMENC = aomenc --passes=1 --end-usage=q --cq-level=40 --kf-max-dist=5 --ivf
# libaom examples (lightfield encoder and bitstream parser)
AOM_EXAMPLES ?= $(HOME)/proj/aom/build/examples

IVF = \
    av1.420.8bit.ivf \
    av1.420.8bit.bt709.ivf \
    av1.420.10bit.ivf \
    av1.444.8bit.ivf \
    av1.mono.8bit.ivf \
    av1.timing.ivf \
    av1.hdr10.svt.ivf \
    av1.superres.ivf \
    av1.tiles.er.ivf \
    av1.resize.ivf \
    av1.sframe.ivf \
    av1.aq.ivf \
    av1.shortsig.ivf \
    av1.globalmotion.ivf \
    av1.screen.ivf \
    av1.sb128.ivf \
    av1.lossless.ivf \
    av1.frameparallel.ivf \
    av1.chromadeltaq.ivf \
    av1.filmgrain.ivf \
    av1.filmgrain.svt.ivf \
    av1.filmgrain.table.ivf \
    av1.metadata.ivf \
    av1.lst.ivf

OBU = av1.420.8bit.bt709.obu

# av1C payload (AV1CodecConfigurationRecord, without the box header)
AV1C = av1.420.10bit.av1c

BSF = $(IVF:=.bsf)


all: $(IVF) $(OBU) $(AV1C) $(BSF)

.PHONY: all check clean


av1.420.8bit.ivf:
	ffmpeg -y $(SRC) $(AOM) -pix_fmt yuv420p -f ivf $@

av1.420.8bit.bt709.ivf:
	ffmpeg -y $(SRC) $(AOM) -pix_fmt yuv420p -color_primaries bt709 \
	    -color_trc bt709 -colorspace bt709 -color_range tv -f ivf $@

av1.420.10bit.ivf:
	ffmpeg -y $(SRC) $(AOM) -pix_fmt yuv420p10le -color_primaries bt2020 \
	    -color_trc smpte2084 -colorspace bt2020nc -color_range tv -f ivf $@

av1.444.8bit.ivf:
	ffmpeg -y $(SRC) $(AOM) -pix_fmt yuv444p -f ivf $@

# aomenc options with no ffmpeg equivalent
av1.mono.8bit.ivf:
	ffmpeg -y $(SRC) -pix_fmt yuv420p -f yuv4mpegpipe - | \
	    aomenc --passes=1 --cpu-used=8 --end-usage=q --cq-level=40 --kf-max-dist=5 \
	    --monochrome --ivf -o $@ -

av1.timing.ivf:
	ffmpeg -y $(SRC) -pix_fmt yuv420p -f yuv4mpegpipe - | \
	    aomenc --passes=1 --cpu-used=8 --end-usage=q --cq-level=40 --kf-max-dist=5 \
	    --timing-info=model --lag-in-frames=0 --ivf -o $@ -

# SVT-AV1: HDR10 with metadata OBUs (content light level, mastering display)
av1.hdr10.svt.ivf:
	ffmpeg -y $(SRC) -pix_fmt yuv420p10le -strict -1 -f yuv4mpegpipe - | \
	    SvtAv1EncApp -i stdin --preset 12 --crf 50 --keyint 5 \
	    --color-primaries 9 --transfer-characteristics 16 \
	    --matrix-coefficients 9 \
	    --mastering-display "G(0.2650,0.6900)B(0.1500,0.0600)R(0.6800,0.3200)WP(0.3127,0.3290)L(1000.0,0.0001)" \
	    --content-light 1000,400 -b $@

# frame header coverage: each stream exercises some uncompressed_header()
# paths (see README.md)
av1.superres.ivf:
	$(Y4M) | $(AOMENC) --cpu-used=8 --superres-mode=1 \
	    --superres-denominator=16 --superres-kf-denominator=12 -o $@ -

# 2x2 tiles in 2 tile groups, error resilient: frame ids, ref_order_hint[],
# and redundant frame headers before the second tile group
av1.tiles.er.ivf:
	$(Y4M) | $(AOMENC) --cpu-used=8 --tile-columns=1 --tile-rows=1 \
	    --num-tile-groups=2 --error-resilient=1 -o $@ -

# frame_size_override_flag, render_size(), frame_size_with_refs()
av1.resize.ivf:
	$(Y4M) | $(AOMENC) --cpu-used=8 --resize-mode=1 --resize-denominator=12 \
	    -o $@ -

# switch frames
av1.sframe.ivf:
	$(Y4M) | $(AOMENC) --cpu-used=8 --sframe-dist=3 --sframe-mode=1 -o $@ -

# segmentation_params()
av1.aq.ivf:
	$(Y4M) | $(AOMENC) --cpu-used=8 --aq-mode=1 -o $@ -

# frame_refs_short_signaling (libaom turns it on in rtc mode, at speed >= 9,
# for small resolutions, when ref frame mvs are off)
av1.shortsig.ivf:
	$(Y4M) | aomenc --rt --cpu-used=10 --end-usage=q --cq-level=40 \
	    --kf-max-dist=5 --ivf --enable-ref-frame-mvs=0 -o $@ -

# global_motion_params(): a scrolling source
av1.globalmotion.ivf:
	ffmpeg -loglevel error -y -f lavfi -i testsrc2=size=352x288:rate=30 \
	    -vf "scroll=h=0.01:v=0.005,scale=176:144" -frames:v 10 \
	    -pix_fmt yuv420p -f yuv4mpegpipe - | \
	    $(AOMENC) --cpu-used=2 --enable-global-motion=1 -o $@ -

# allow_intrabc (screen content)
av1.screen.ivf:
	ffmpeg -loglevel error -y -f lavfi -i testsrc=size=176x144:rate=30 \
	    -frames:v 3 -pix_fmt yuv420p -f yuv4mpegpipe - | \
	    $(AOMENC) --cpu-used=2 --tune-content=screen --enable-intrabc=1 \
	    -o $@ -

# 128x128 superblocks, loop restoration, quantizer matrices, delta q
av1.sb128.ivf:
	$(Y4M) | $(AOMENC) --cpu-used=4 --sb-size=128 --enable-restoration=1 \
	    --enable-qm=1 --deltaq-mode=1 --enable-tpl-model=1 -o $@ -

# CodedLossless (base_q_idx 0): no loop filter, cdef, or lr params
av1.lossless.ivf:
	ffmpeg -loglevel error -y -f lavfi -i testsrc=size=176x144:rate=30 \
	    -frames:v 3 -pix_fmt yuv420p -f yuv4mpegpipe - | \
	    $(AOMENC) --cpu-used=8 --lossless=1 -o $@ -

# quantization_params() with coded chroma delta q values
av1.chromadeltaq.ivf:
	ffmpeg -loglevel error -y -f lavfi -i testsrc=size=176x144:rate=30 \
	    -frames:v 3 -pix_fmt yuv420p -f yuv4mpegpipe - | \
	    $(AOMENC) --cpu-used=8 --enable-chroma-deltaq=1 -o $@ -

# disable_frame_end_update_cdf
av1.frameparallel.ivf:
	$(Y4M) | $(AOMENC) --cpu-used=8 --frame-parallel=1 -o $@ -

# film_grain_params()
av1.filmgrain.ivf:
	$(Y4M) | $(AOMENC) --cpu-used=8 --film-grain-test=1 -o $@ -

av1.filmgrain.svt.ivf:
	$(Y4M) | SvtAv1EncApp -i stdin --preset 12 --crf 50 --keyint 5 \
	    --film-grain 8 -b $@

# film grain from a table whose second entry does not update the params:
# update_grain = 0, and film_grain_params_ref_idx (load_grain_params())
av1.filmgrain.table.ivf: av1.filmgrain.table.txt
	$(Y4M) | $(AOMENC) --cpu-used=8 --film-grain-table=$< -o $@ -

# metadata_scalability() and metadata_timecode(), which no encoder writes:
# built by ivf_utils.py, and inserted in the first 3 temporal units
av1.metadata.ivf: av1.420.8bit.ivf ivf_utils.py
	./ivf_utils.py add-metadata $< $@

# large scale tile: 4 128x128 lightfield images (2x2, one anchor frame),
# then a camera frame header and a tile list OBU (tile_list_obu()). The
# libaom examples write a 0/0 IVF frame rate, which ffmpeg refuses.
av1.lst.ivf: ivf_utils.py
	ffmpeg -loglevel error -y -f lavfi -i testsrc=size=128x128:rate=30 \
	    -frames:v 4 -pix_fmt yuv420p -f rawvideo lst.yuv
	$(AOM_EXAMPLES)/lightfield_encoder 128 128 lst.yuv lst.lf.ivf 2 2 2
	printf 'Frame 0\n2 0 0 0\n3 0 1 1\n' > lst.tile_list.txt
	$(AOM_EXAMPLES)/lightfield_bitstream_parsing lst.lf.ivf lst.tl.ivf 1 \
	    lst.tile_list.txt
	./ivf_utils.py set-rate lst.tl.ivf $@ 30 1
	\rm -f lst.yuv lst.lf.ivf lst.tile_list.txt lst.tl.ivf fc0?? fh0??

# low-overhead bitstream format (Section 5.2), as in an MP4 sample
av1.420.8bit.bt709.obu: av1.420.8bit.bt709.ivf
	ffmpeg -y -i $^ -c:v copy -f obu $@

%.mp4: %.ivf
	ffmpeg -y -i $^ -c:v copy -f mp4 $@

%.av1c: %.mp4
	./extract_box.py av1C $^ $@

%.ivf.bsf: %.ivf
	ffmpeg -i $^ -c:v copy -bsf:v trace_headers -f null - > $@ 2>&1

# cross-check the av1obu dump of every stream against its trace
AV1OBU ?= ../build/tools/av1obu

check: $(BSF)
	./check_trace.py --av1obu $(AV1OBU) $(IVF)

clean:
	\rm -f $(IVF) $(OBU) $(AV1C) $(BSF)
