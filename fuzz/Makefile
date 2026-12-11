# Regenerate the fuzzers (and their seed corpus) from the unit tests.
#
# Each fuzzer is produced by converter.py out of the code between the
# "fuzzer::conv: begin" and "fuzzer::conv: end" markers in the matching
# unit test, and its seed corpus out of the "fuzzer::conv: data" buffers.

FUZZERS = \
    av1_obu_header_parser_fuzzer.cc \
    av1_timing_info_parser_fuzzer.cc \
    av1_decoder_model_info_parser_fuzzer.cc \
    av1_color_config_parser_fuzzer.cc \
    av1_sequence_header_parser_fuzzer.cc \
    av1_metadata_parser_fuzzer.cc \
    av1_frame_size_parser_fuzzer.cc \
    av1_tile_info_parser_fuzzer.cc \
    av1_quantization_params_parser_fuzzer.cc \
    av1_segmentation_params_parser_fuzzer.cc \
    av1_loop_filter_params_parser_fuzzer.cc \
    av1_cdef_params_parser_fuzzer.cc \
    av1_lr_params_parser_fuzzer.cc \
    av1_global_motion_params_parser_fuzzer.cc \
    av1_film_grain_params_parser_fuzzer.cc \
    av1_frame_header_parser_fuzzer.cc \
    av1_tile_group_parser_fuzzer.cc \
    av1_tile_list_parser_fuzzer.cc \
    av1_obu_parser_fuzzer.cc \
    av1_ivf_parser_fuzzer.cc \
    av1_bitstream_parser_fuzzer.cc \
    av1_configuration_box_parser_fuzzer.cc


all: $(FUZZERS)

av1_%_fuzzer.cc: ../test/av1_%_unittest.cc converter.py
	./converter.py $< ./

clean:
	\rm -rf $(FUZZERS) corpus/
