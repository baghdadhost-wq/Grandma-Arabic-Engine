# ============================================================================
# lv_arabic - standalone, self-contained static library for LVGL 9.3.
# Produces liblv_arabic.a bundling the Grandma Arabic Engine + the lv_arabic layer,
# so an application only links ONE archive and includes ONE header directory.
#
#   cmake -S . -B build && cmake --build build
#   -> build/liblv_arabic.a   (+ the test executable)
#
# For an application:  target_link_libraries(app lv_arabic)
#                      target_include_directories(app PRIVATE <engine>/include <engine>/lv_arabic)
# ============================================================================
cmake_minimum_required(VERSION 3.10)
project(lv_arabic C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Os -ffunction-sections -fdata-sections)

# engine root is the parent directory
get_filename_component(GAE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

set(LV_ARABIC_SRC
    ${GAE_ROOT}/src/gae_utf8.c
    ${GAE_ROOT}/src/gae_tables.c
    ${GAE_ROOT}/src/gae_shape.c
    ${GAE_ROOT}/src/gae_bidi.c
    ${GAE_ROOT}/src/gae_text.c
    ${GAE_ROOT}/src/gae_lang.c
    ${GAE_ROOT}/src/gae_font.c
    ${GAE_ROOT}/src/gae_resource.c
    ${GAE_ROOT}/src/gae_compat.c
    ${GAE_ROOT}/src/gae_digits.c
    ${GAE_ROOT}/src/gae_justify.c
    ${GAE_ROOT}/lvgl/gae_lvgl.c
    ${CMAKE_CURRENT_SOURCE_DIR}/lv_arabic.c)

add_library(lv_arabic STATIC ${LV_ARABIC_SRC})
target_include_directories(lv_arabic PUBLIC
    ${GAE_ROOT}/include ${GAE_ROOT}/arabic ${GAE_ROOT}/lvgl ${CMAKE_CURRENT_SOURCE_DIR})

# Optional LVGL bindings: -DGAE_WITH_LVGL=ON with lvgl on the include path.
option(GAE_WITH_LVGL "compile the lv_* label bindings" OFF)
if(GAE_WITH_LVGL)
  target_compile_definitions(lv_arabic PUBLIC GAE_WITH_LVGL)
endif()

enable_testing()
add_executable(test_lv_arabic tests/test_lv_arabic.c)
target_link_libraries(test_lv_arabic lv_arabic)
add_test(NAME test_lv_arabic COMMAND test_lv_arabic)
