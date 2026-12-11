include_directories(PUBLIC ../include)

include_directories(PUBLIC ../src)

# MacOS requirements
include_directories(PUBLIC /usr/local/include)
link_directories(/usr/local/lib)

add_compile_definitions(FDUMP_DEFINE)

# the top level CMakeLists.txt instruments everything, including the
# library, with -fsanitize=address,undefined -fsanitize=fuzzer-no-link.
# Only the libFuzzer entry point is added here, where the targets are.
add_link_options(-fsanitize=fuzzer)

function(add_fuzzer TARGET)
  if(NOT WIN32)
    add_executable(${TARGET} ${TARGET}.cc)
    target_link_libraries(${TARGET} PUBLIC av1obu)
  endif()
endfunction()

add_fuzzer(av1_obu_header_parser_fuzzer)
add_fuzzer(av1_timing_info_parser_fuzzer)
add_fuzzer(av1_decoder_model_info_parser_fuzzer)
add_fuzzer(av1_color_config_parser_fuzzer)
add_fuzzer(av1_sequence_header_parser_fuzzer)
add_fuzzer(av1_metadata_parser_fuzzer)
add_fuzzer(av1_frame_size_parser_fuzzer)
add_fuzzer(av1_tile_info_parser_fuzzer)
add_fuzzer(av1_quantization_params_parser_fuzzer)
add_fuzzer(av1_segmentation_params_parser_fuzzer)
add_fuzzer(av1_loop_filter_params_parser_fuzzer)
add_fuzzer(av1_cdef_params_parser_fuzzer)
add_fuzzer(av1_lr_params_parser_fuzzer)
add_fuzzer(av1_global_motion_params_parser_fuzzer)
add_fuzzer(av1_film_grain_params_parser_fuzzer)
add_fuzzer(av1_frame_header_parser_fuzzer)
add_fuzzer(av1_tile_group_parser_fuzzer)
add_fuzzer(av1_tile_list_parser_fuzzer)
add_fuzzer(av1_obu_parser_fuzzer)
add_fuzzer(av1_ivf_parser_fuzzer)
add_fuzzer(av1_bitstream_parser_fuzzer)
add_fuzzer(av1_configuration_box_parser_fuzzer)
