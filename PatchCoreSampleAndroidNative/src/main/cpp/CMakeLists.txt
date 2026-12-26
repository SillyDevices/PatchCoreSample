cmake_minimum_required(VERSION 3.22.1)
project(sampleNativeinterface)

find_package(PatchCore-Sample REQUIRED CONFIG)
find_package(PatchCore REQUIRED CONFIG)

add_library(sampleNativeinterface SHARED jni/SampleJni.cpp)
target_compile_features(sampleNativeinterface PRIVATE cxx_std_17)
target_link_libraries(sampleNativeinterface PRIVATE
        PatchCore-Sample::PatchCoreSampleLib
        PatchCore::PatchCore
        log
)
