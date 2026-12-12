cmake_minimum_required(VERSION 3.10)
project(grandma_arabic_engine C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Os -ffunction-sections -fdata-sections)

set(GAE_CORE
    src/gae_utf8.c
    src/gae_tables.c
    src/gae_shape.c
    src/gae_bidi.c
    src/gae_text.c
    src/gae_lang.c
    src/gae_font.c
    src/gae_resource.c
    src/gae_compat.c
    src/gae_digits.c
    src/gae_justify.c
    lvgl/gae_lvgl.c)

# static library: libgrandma_arabic.a
add_library(grandma_arabic STATIC ${GAE_CORE})
target_include_directories(grandma_arabic PUBLIC include arabic lvgl)

# desktop simulator
add_executable(gae_sim simulator/gae_sim.c)
target_compile_definitions(gae_sim PRIVATE GAE_SIM_MAIN)
target_link_libraries(gae_sim grandma_arabic)

# tests
enable_testing()
add_executable(gae_tests tests/test_all.c)
target_link_libraries(gae_tests grandma_arabic)
add_test(NAME gae_tests COMMAND gae_tests)

add_executable(gae_smoke tests/smoke.c)
target_link_libraries(gae_smoke grandma_arabic)

add_executable(gae_test_edge tests/test_edge.c)
target_link_libraries(gae_test_edge grandma_arabic)
add_test(NAME gae_test_edge COMMAND gae_test_edge)

find_package(Threads)
add_executable(gae_test_threads tests/test_threads.c)
target_link_libraries(gae_test_threads grandma_arabic Threads::Threads)
add_test(NAME gae_test_threads COMMAND gae_test_threads)

add_executable(gae_test_ctx tests/test_ctx.c)
target_link_libraries(gae_test_ctx grandma_arabic Threads::Threads)
add_test(NAME gae_test_ctx COMMAND gae_test_ctx)

add_executable(gae_test_realfont tests/test_realfont.c)
target_include_directories(gae_test_realfont PRIVATE tests)
target_link_libraries(gae_test_realfont grandma_arabic)
add_test(NAME gae_test_realfont COMMAND gae_test_realfont)

# v4.0: digits / kashida / pixel-wrap / options
add_executable(gae_test_v4 tests/test_v4.c)
target_include_directories(gae_test_v4 PRIVATE tests)
target_link_libraries(gae_test_v4 grandma_arabic)
add_test(NAME gae_test_v4 COMMAND gae_test_v4)
