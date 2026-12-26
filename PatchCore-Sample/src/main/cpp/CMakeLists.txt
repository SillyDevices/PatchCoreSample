cmake_minimum_required(VERSION 3.22.1)
project(PatchCoreSampleLib)

if(ANDROID)
    find_package(PatchCore REQUIRED CONFIG)
    set(BUILD_SHARED_LIBS ON)
endif()

add_library(PatchCoreSampleLib
        patchcore/sample/DefaultSampleProvider.cpp
        patchcore/modules/OneShotPlayerModule.cpp
        patchcore/module/factory/SampleModuleFactory.cpp
)
target_compile_features(PatchCoreSampleLib PUBLIC cxx_std_17)
target_include_directories(PatchCoreSampleLib PUBLIC sample_include)
target_link_libraries(PatchCoreSampleLib PUBLIC PatchCore::PatchCore)
