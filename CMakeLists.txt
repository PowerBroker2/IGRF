cmake_minimum_required(VERSION 3.14)
project(IGRF VERSION 0.0.1 DESCRIPTION "International Geomagnetic Reference Field" LANGUAGES CXX)

add_library(igrf src/IGRFModel.cpp src/IGRFModel.h src/GeomagneticField.h
                 src/IGRFGeneratedCoefficients.inc src/IGRFModelMetadata.inc src/IGRF.h src/IGRF_LUTs.h)
target_compile_features(igrf PUBLIC cxx_std_11)
target_include_directories(igrf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  include(CTest)
  if(BUILD_TESTING)
    add_executable(igrf_test tests/igrf_test.cpp)
    target_link_libraries(igrf_test PRIVATE igrf)
    add_test(NAME igrf_reference COMMAND igrf_test)
    find_package(Python3 3.8 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
      add_test(NAME igrf_model_import
               COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_model_import.py")
    endif()

    set(IGRF_WMM_SOURCE "" CACHE PATH "Optional WMM source directory for the interchange test")
    if(IGRF_WMM_SOURCE)
      add_subdirectory("${IGRF_WMM_SOURCE}" wmm)
      add_executable(geomagnetic_test tests/geomagnetic_test.cpp)
      target_link_libraries(geomagnetic_test PRIVATE igrf wmm)
      add_test(NAME geomagnetic_interchange COMMAND geomagnetic_test)
    endif()
  endif()
endif()
