find_package(GTest REQUIRED)

include_directories(PUBLIC ../src)

# MacOS requirements
include_directories(PUBLIC /usr/local/include)
link_directories(/usr/local/lib)

add_compile_definitions(FDUMP_DEFINE)

function(add_av1obu_test TARGET)
  add_executable(${TARGET} ${TARGET}.cc)
  add_test(${TARGET} ${TARGET})
  target_link_libraries(${TARGET} PUBLIC av1obu)
  target_link_libraries(${TARGET} PUBLIC GTest::gtest GTest::gtest_main)
endfunction()

add_av1obu_test(av1_common_unittest)
add_av1obu_test(av1_obu_header_parser_unittest)
add_av1obu_test(av1_timing_info_parser_unittest)
add_av1obu_test(av1_decoder_model_info_parser_unittest)
add_av1obu_test(av1_color_config_parser_unittest)
add_av1obu_test(av1_sequence_header_parser_unittest)
add_av1obu_test(av1_metadata_parser_unittest)
add_av1obu_test(av1_frame_size_parser_unittest)
add_av1obu_test(av1_tile_info_parser_unittest)
add_av1obu_test(av1_quantization_params_parser_unittest)
add_av1obu_test(av1_segmentation_params_parser_unittest)
add_av1obu_test(av1_loop_filter_params_parser_unittest)
add_av1obu_test(av1_frame_header_parser_unittest)
add_av1obu_test(av1_obu_parser_unittest)
add_av1obu_test(av1_ivf_parser_unittest)
add_av1obu_test(av1_bitstream_parser_unittest)
add_av1obu_test(av1_configuration_box_parser_unittest)
