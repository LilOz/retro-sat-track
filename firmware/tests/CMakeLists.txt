cmake_minimum_required(VERSION 3.16)
project(orbit_checks LANGUAGES C CXX)
enable_testing()
set(sgp4 "${CMAKE_CURRENT_SOURCE_DIR}/../.pio/libdeps/tracker/SparkFun SGP4 Arduino Library/src")
add_executable(check-tracking tracking.cpp ../src/elements.cpp ../src/orbit_model.cpp
               ../src/ui/orbit_ui.cpp
               "${sgp4}/sgp4unit.cpp" "${sgp4}/sgp4ext.cpp")
target_compile_features(check-tracking PRIVATE cxx_std_17)
target_include_directories(check-tracking PRIVATE ../src "${sgp4}")
# Keep reference assertions active in release builds too.
if(MSVC)
    target_compile_options(check-tracking PRIVATE /UNDEBUG)
else()
    target_compile_options(check-tracking PRIVATE -UNDEBUG)
endif()
add_test(NAME orbital-reference COMMAND check-tracking)

set(astronomy "${CMAKE_CURRENT_SOURCE_DIR}/../lib/astronomy-engine")
add_executable(check-sky sky.cpp ../src/sky.cpp "${astronomy}/astronomy.c")
target_compile_features(check-sky PRIVATE cxx_std_17)
target_compile_definitions(check-sky PRIVATE ASTRONOMY_ENGINE_WHOLE_SECOND)
target_include_directories(check-sky PRIVATE ../src "${astronomy}")
add_test(NAME sky-reference COMMAND check-sky)
