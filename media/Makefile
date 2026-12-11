# Small AV1 test streams (IVF and low-overhead OBU format).
#
# All the streams are 10 frames of 176x144 testsrc. They are kept tiny on
# purpose: their bytes feed the unit tests and the fuzzing corpus.

SRC = -f lavfi -i testsrc=size=176x144:rate=30 -frames:v 10
AOM = -c:v libaom-av1 -cpu-used 8 -crf 40 -g 5

IVF = \
    av1.420.8bit.ivf \
    av1.420.8bit.bt709.ivf \
    av1.420.10bit.ivf \
    av1.444.8bit.ivf \
    av1.mono.8bit.ivf \
    av1.timing.ivf \
    av1.hdr10.svt.ivf

OBU = av1.420.8bit.bt709.obu

# av1C payload (AV1CodecConfigurationRecord, without the box header)
AV1C = av1.420.10bit.av1c

BSF = $(IVF:=.bsf)


all: $(IVF) $(OBU) $(AV1C) $(BSF)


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

# low-overhead bitstream format (Section 5.2), as in an MP4 sample
av1.420.8bit.bt709.obu: av1.420.8bit.bt709.ivf
	ffmpeg -y -i $^ -c:v copy -f obu $@

%.mp4: %.ivf
	ffmpeg -y -i $^ -c:v copy -f mp4 $@

%.av1c: %.mp4
	./extract_box.py av1C $^ $@

%.ivf.bsf: %.ivf
	ffmpeg -i $^ -c:v copy -bsf:v trace_headers -f null - > $@ 2>&1

clean:
	\rm -f $(IVF) $(OBU) $(AV1C) $(BSF)
