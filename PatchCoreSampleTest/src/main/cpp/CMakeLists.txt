cmake_minimum_required(VERSION 3.22.1)
project(sampleNativeTests)

if(NOT EXISTS "${PATCHCORE_GTEST_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Native tests require PatchCore/PatchCoreTest/src/main/cpp/gtest in a nested or sibling checkout")
endif()
add_subdirectory("${PATCHCORE_GTEST_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/gtest" EXCLUDE_FROM_ALL)

find_package(PatchCore-Sample REQUIRED CONFIG)
find_package(PatchCore REQUIRED CONFIG)

add_library(sampleNativeTests SHARED
        jni_runner.cpp
        test/sampleTest.cpp
)
target_compile_features(sampleNativeTests PRIVATE cxx_std_17)
target_link_libraries(sampleNativeTests PRIVATE
        PatchCore-Sample::PatchCoreSampleLib
        PatchCore::PatchCore
        gtest
        log
)
