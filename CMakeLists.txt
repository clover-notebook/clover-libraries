# The headers need no build: copy the one you want next to your program.
# With CMake, you can also use add_subdirectory(clover-libraries) and link
# clover::plot, clover::picture, clover::sound, clover::stats,
# clover::soundfont or clover::microui_raylib.
cmake_minimum_required(VERSION 3.15)
project(clover_libraries LANGUAGES C CXX)

foreach(library plot picture sound stats microui_raylib)
  add_library(clover_${library} INTERFACE)
  add_library(clover::${library} ALIAS clover_${library})
  target_include_directories(clover_${library} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${library})
endforeach()
# Only Unix systems have a separate math library.
if(UNIX)
  target_link_libraries(clover_stats INTERFACE m)
endif()
# It needs the folder of TinySoundFont's tsf.h, so it is built only on request.
add_library(clover_soundfont STATIC EXCLUDE_FROM_ALL soundfont/soundfont.c)
add_library(clover::soundfont ALIAS clover_soundfont)
set_target_properties(clover_soundfont PROPERTIES C_STANDARD 99)
target_include_directories(clover_soundfont PUBLIC soundfont ${TINYSOUNDFONT_DIR})
if(UNIX)
  target_link_libraries(clover_soundfont PUBLIC m)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  enable_testing()
  include(tests/tests.cmake)
endif()
