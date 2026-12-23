# Siren603: Emergency Call Ambulance on core603 (the submodule core/).
# Begun from core603's test app (core/tests/app), the smallest game on it.
cmake_minimum_required(VERSION 3.20)
project(Siren603 CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -g")
# a*b+c never fused: the interpreter and the translated code must agree
add_compile_options(-ffp-contract=off)
if(WIN32)
  add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES)
  add_link_options(-static)
endif()
option(D2_FETCH_SDL "Fetch and build SDL3 (static) instead of the system's" OFF)
option(D2_HEADLESS_ONLY "Build only the headless tool, without SDL" OFF)
# the core: -DCORE_DIR=../core603 builds against a working checkout of it
set(CORE_DIR ${CMAKE_SOURCE_DIR}/core CACHE PATH "core603's folder (default: the submodule core/)")
if(NOT ANDROID)
  enable_testing()   # before the core: its core603_tests runs under ctest here too
endif()

add_subdirectory(${CORE_DIR} core603)

# MAME's ROM table (tools/romsets.json, BSD-3 data) built into the program
set(ROMSETS_C ${CMAKE_BINARY_DIR}/romsets_json.c)
add_custom_command(OUTPUT ${ROMSETS_C}
  COMMAND ${CMAKE_COMMAND} -DIN=${CMAKE_SOURCE_DIR}/tools/romsets.json -DOUT=${ROMSETS_C} -DNAME=romsets_json -P ${CORE_DIR}/tools/embed.cmake
  DEPENDS ${CMAKE_SOURCE_DIR}/tools/romsets.json ${CORE_DIR}/tools/embed.cmake COMMENT "embedding romsets.json")

# the program's version (src/version.h; core/tools/version.cmake): checked on every build,
# the source rewritten only when it changed
set(SIREN603_VERSION "" CACHE STRING "the program's version (empty: SIREN603_VERSION from the environment, else git describe)")
set(VERSION_CPP ${CMAKE_BINARY_DIR}/version.cpp)
add_custom_target(version_cpp
  COMMAND ${CMAKE_COMMAND} -DOUT=${VERSION_CPP} -DSRC=${CMAKE_SOURCE_DIR} -DVERSION=${SIREN603_VERSION} -DVERSION_ENV=SIREN603_VERSION -DVERSION_FUNC=siren603_version -P ${CORE_DIR}/tools/version.cmake
  BYPRODUCTS ${VERSION_CPP} COMMENT "the program's version")

add_library(siren603_game STATIC src/game_module.cpp src/look.cpp src/menu_band.cpp src/menu_sound.cpp src/menu_font.cpp ${ROMSETS_C} ${VERSION_CPP})
add_dependencies(siren603_game version_cpp)
target_include_directories(siren603_game PRIVATE ${CMAKE_SOURCE_DIR}/src)   # version.cpp: src/version.h
target_link_libraries(siren603_game PUBLIC core603_ui)

add_executable(siren603_headless src/headless_main.cpp ${CORE603_WIN_RC})
target_link_libraries(siren603_headless core603_headless siren603_game)

if(D2_HEADLESS_ONLY)
  return()
endif()
if(ANDROID)
  # SDL's Java activity loads libmain.so and calls SDL_main (SDL_main.h renames main)
  add_library(siren603 SHARED src/main.cpp)
  set_target_properties(siren603 PROPERTIES OUTPUT_NAME main)
  add_dependencies(siren603 hook_impl main_hook)   # libadrenotools' hooks, put in the APK beside it
else()
  add_executable(siren603 src/main.cpp ${CORE603_WIN_RC})
endif()
if(WIN32)
  set_target_properties(siren603 PROPERTIES WIN32_EXECUTABLE ON)
endif()
target_link_libraries(siren603 core603_app siren603_game)
target_compile_options(siren603 PRIVATE -Wall -Wextra -Wno-missing-field-initializers -Wno-unused-parameter)
if(D2_FETCH_SDL AND NOT ANDROID)
  target_link_options(siren603 PRIVATE -static-libstdc++ -static-libgcc)
endif()
