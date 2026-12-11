option(AV1OBU_SMALL_FOOTPRINT "small footprint build" OFF)

if(AV1OBU_SMALL_FOOTPRINT)
  message(STATUS "tools: small footprint selected")
  add_compile_definitions(SMALL_FOOTPRINT)
else()
  message(STATUS "tools: normal footprint selected")
  add_compile_definitions(FDUMP_DEFINE)
  add_compile_definitions(FPRINT_ERRORS)
endif()

add_executable(av1obu-bin av1obu.cc)
target_include_directories(av1obu-bin PUBLIC ../src)
target_link_libraries(av1obu-bin PUBLIC av1obu)
# rename executable using target properties
set_target_properties(av1obu-bin PROPERTIES OUTPUT_NAME av1obu)

# getopt port needed on windows
if(WIN32)
  target_include_directories(av1obu-bin PRIVATE ../ya_getopt)
  target_sources(av1obu-bin PRIVATE ../ya_getopt/ya_getopt.c)
endif()
