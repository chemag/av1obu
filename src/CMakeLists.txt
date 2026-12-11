option(AV1OBU_SMALL_FOOTPRINT "small footprint build" OFF)

if(AV1OBU_SMALL_FOOTPRINT)
  message(STATUS "src: small footprint selected")
  add_compile_definitions(SMALL_FOOTPRINT)
else()
  message(STATUS "src: normal footprint selected")
  add_compile_definitions(FDUMP_DEFINE)
  add_compile_definitions(FPRINT_ERRORS)
endif()

add_library(av1obu
    rtc_common.cc
    av1_common.cc
    av1_utils.cc
    av1_obu_header_parser.cc
    av1_timing_info_parser.cc
    av1_decoder_model_info_parser.cc
    av1_color_config_parser.cc
    av1_sequence_header_parser.cc
    av1_metadata_parser.cc
    av1_frame_size_parser.cc
    av1_tile_info_parser.cc
    av1_quantization_params_parser.cc
    av1_segmentation_params_parser.cc
    av1_loop_filter_params_parser.cc
    av1_cdef_params_parser.cc
    av1_lr_params_parser.cc
    av1_global_motion_params_parser.cc
    av1_film_grain_params_parser.cc
    av1_frame_header_parser.cc
    av1_tile_group_parser.cc
    av1_tile_list_parser.cc
    av1_obu_parser.cc
    av1_ivf_parser.cc
    av1_bitstream_parser.cc
    av1_configuration_box_parser.cc
)

target_include_directories(av1obu PUBLIC ../include/)

# https://cmake.org/cmake/help/latest/guide/tutorial/index.html#adding-a-version-number-and-configured-header-file
configure_file(config.h.in config.h)

# this allows the 'config.h' file to be used throughout the program
target_include_directories(av1obu PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")
