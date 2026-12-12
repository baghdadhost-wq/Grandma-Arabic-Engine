# Grandma Arabic Engine v4.0
cmake_minimum_required(VERSION 3.13)
project(grandma_arabic_engine VERSION 4.0.0 LANGUAGES C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(GAE_BUILD_TESTS   "Build host tests (desktop / ARM Linux)" ON)
option(GAE_SANITIZE      "Build with ASan+UBSan (host only)" OFF)
option(GAE_WITH_FONTS    "Link the bundled Noto bitmap fonts into the library" ON)
set(GAE_UCD_DIR "" CACHE PATH "Directory holding Unicode 15.1 test files (BidiTest.txt, auxiliary/...) for conformance tests")
set(GAE_LVGL_LIB "" CACHE FILEPATH "Prebuilt liblvgl.a (LVGL 9.3.0) for the LVGL demo")
set(GAE_LVGL_DIR "" CACHE PATH "LVGL 9.3.0 source dir (headers) for the LVGL demo")
set(GAE_LVGL_CONF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lvgl-demo" CACHE PATH "Directory of lv_conf.h")

add_compile_options(-Wall -Wextra -Wshadow -Wstrict-prototypes -ffunction-sections -fdata-sections)
if(GAE_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  add_link_options(-fsanitize=address,undefined)
endif()

set(GAE_CORE
  src/gae_utf8.c src/gae_ucd.c src/gae_bidi.c src/gae_breaks.c src/gae_engine.c
  src/gae_bfont.c src/gae_layout.c src/gae_render.c src/gae_i18n.c
  src/gae_legacy.c src/gae_lang.c src/gae_font.c src/gae_resource.c src/gae_compat.c
  lvgl/gae_lvgl.c)
set(GAE_FONTS
  fonts/gae_font_ar_16.c fonts/gae_font_ar_20.c fonts/gae_font_ar_24.c fonts/gae_font_ar_32.c
  fonts/gae_font_lat_16.c fonts/gae_font_lat_20.c fonts/gae_font_lat_24.c fonts/gae_font_lat_32.c)

if(GAE_WITH_FONTS)
  add_library(grandma_arabic STATIC ${GAE_CORE} ${GAE_FONTS})
else()
  add_library(grandma_arabic STATIC ${GAE_CORE})
endif()
target_include_directories(grandma_arabic PUBLIC include fonts lvgl PRIVATE src)
set_target_properties(grandma_arabic PROPERTIES OUTPUT_NAME grandma_arabic)

if(NOT GAE_BUILD_TESTS)
  return()
endif()

enable_testing()
find_package(Threads)
set(GAE_EMU "")
if(CMAKE_CROSSCOMPILING_EMULATOR)
  set(GAE_EMU ${CMAKE_CROSSCOMPILING_EMULATOR})
endif()

# desktop simulator (v3)
add_executable(gae_sim simulator/gae_sim.c)
target_compile_definitions(gae_sim PRIVATE GAE_SIM_MAIN)
target_link_libraries(gae_sim grandma_arabic)

# v3 test-suite, unchanged except where documented in TEST_RESULTS.md
foreach(t gae_tests:tests/test_all.c gae_test_edge:tests/test_edge.c gae_test_realfont:tests/test_realfont.c)
  string(REPLACE ":" ";" p ${t})
  list(GET p 0 n)
  list(GET p 1 f)
  add_executable(${n} ${f})
  target_include_directories(${n} PRIVATE tests)
  target_link_libraries(${n} grandma_arabic)
  add_test(NAME ${n} COMMAND ${n})
endforeach()
add_executable(gae_smoke tests/smoke.c)
target_link_libraries(gae_smoke grandma_arabic)
foreach(n gae_test_threads gae_test_ctx)
  string(REPLACE "gae_" "" f ${n})
  add_executable(${n} tests/${f}.c)
  target_link_libraries(${n} grandma_arabic Threads::Threads)
  add_test(NAME ${n} COMMAND ${n})
endforeach()

# v4 regression tests
foreach(n test_v4_core test_v4_layout test_v4_i18n test_v4_threads example_integration)
  add_executable(${n} tests/v4/${n}.c)
  target_include_directories(${n} PRIVATE src tests/v4)
  target_link_libraries(${n} grandma_arabic Threads::Threads)
  add_test(NAME ${n} COMMAND ${n})
endforeach()

# Unicode conformance (official 15.1 test files)
add_executable(test_bidi_conformance tests/conformance/test_bidi_conformance.c)
target_include_directories(test_bidi_conformance PRIVATE src)
target_link_libraries(test_bidi_conformance grandma_arabic)
add_executable(test_break_conformance tests/conformance/test_break_conformance.c)
target_include_directories(test_break_conformance PRIVATE src)
target_link_libraries(test_break_conformance grandma_arabic)
if(GAE_UCD_DIR)
  add_test(NAME uax9_bidi_conformance COMMAND test_bidi_conformance
           ${GAE_UCD_DIR}/BidiTest.txt ${GAE_UCD_DIR}/BidiCharacterTest.txt)
  add_test(NAME uax14_uax29_break_conformance COMMAND test_break_conformance
           ${GAE_UCD_DIR}/auxiliary/LineBreakTest.txt ${GAE_UCD_DIR}/auxiliary/GraphemeBreakTest.txt
           ${GAE_UCD_DIR}/auxiliary/WordBreakTest.txt)
endif()

# tools
add_executable(gae_render_text tests/tools/render_sentences.c)
target_link_libraries(gae_render_text grandma_arabic)
add_executable(gae_bench tests/bench.c)
target_link_libraries(gae_bench grandma_arabic)

# LVGL 9.3 standalone demo (desktop, offscreen framebuffer -> PNG/PGM)
if(GAE_LVGL_LIB AND GAE_LVGL_DIR)
  add_executable(gae_lvgl_demo lvgl-demo/demo_main.c lvgl-demo/demo_screens.c)
  target_compile_definitions(gae_lvgl_demo PRIVATE GAE_WITH_LVGL LV_CONF_INCLUDE_SIMPLE)
  target_include_directories(gae_lvgl_demo PRIVATE ${GAE_LVGL_CONF_DIR} ${GAE_LVGL_DIR} ${GAE_LVGL_DIR}/src lvgl-demo)
  target_sources(gae_lvgl_demo PRIVATE lvgl/gae_lvgl.c)
  target_link_libraries(gae_lvgl_demo grandma_arabic ${GAE_LVGL_LIB} m)
endif()
