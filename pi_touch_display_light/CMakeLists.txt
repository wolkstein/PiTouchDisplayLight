cmake_minimum_required(VERSION 3.16)
project(pi_touch_display_light C)

set(CMAKE_C_STANDARD 11)
option(PTDL_WITH_DRM "Build with DRM/KMS output and evdev touch" ON)
set(PTDL_LVGL_DIR "" CACHE PATH "Existing LVGL source tree (fetched otherwise)")
set(PTDL_LVGL_TAG "v9.6.1" CACHE STRING "LVGL version")

# LVGL: our own lv_conf.h, no examples or demos
set(LV_BUILD_CONF_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
if(PTDL_WITH_DRM)
  add_compile_definitions(PTDL_WITH_DRM=1)
endif()

if(PTDL_LVGL_DIR)
  add_subdirectory(${PTDL_LVGL_DIR} lvgl EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(lvgl GIT_REPOSITORY https://github.com/lvgl/lvgl.git GIT_TAG ${PTDL_LVGL_TAG} GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(lvgl)
endif()

add_executable(pi-touch-display-light src/main.c src/config.c src/ha.c src/ws.c src/web.c src/places.c src/places_fetch.c src/test.c src/png_out.c
  src/ui.c src/ui_weather.c src/ui_number.c src/ui_gauge.c src/ui_bar.c src/ui_value.c src/ui_switch.c src/ui_trip.c src/ui_places.c src/ui_energy.c
  src/integrations/aferiy_p280/ui_aferiy_p280.c)
target_compile_options(pi-touch-display-light PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations)
target_include_directories(pi-touch-display-light PRIVATE src)
# Test build only, never in a release: the scripted finger of tools/test_touch.py
set(PTDL_FINGER "" CACHE FILEPATH "Path of tools/check/touch/finger.c, empty = no test code")
if(PTDL_FINGER)
  target_sources(pi-touch-display-light PRIVATE ${PTDL_FINGER})
  set_source_files_properties(${PTDL_FINGER} PROPERTIES COMPILE_OPTIONS "-Werror;-Wno-error=cpp")     # cpp: notes in LVGL headers
  target_compile_definitions(pi-touch-display-light PRIVATE PTDL_FINGER=1)
  target_compile_options(pi-touch-display-light PRIVATE -g)
endif()
find_package(Threads REQUIRED)
find_package(CURL REQUIRED)
target_link_libraries(pi-touch-display-light PRIVATE lvgl cjson m Threads::Threads CURL::libcurl)

if(PTDL_WITH_DRM)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LIBDRM REQUIRED libdrm)
  target_include_directories(lvgl PUBLIC ${LIBDRM_INCLUDE_DIRS})
  target_link_libraries(pi-touch-display-light PRIVATE ${LIBDRM_LIBRARIES})
endif()
