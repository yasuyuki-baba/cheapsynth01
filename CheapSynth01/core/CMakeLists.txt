include(FetchContent)
set(tinyxml2_BUILD_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(tinyxml2 GIT_REPOSITORY https://github.com/leethomason/tinyxml2.git GIT_TAG 10.0.0 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(tinyxml2)
set_target_properties(tinyxml2 PROPERTIES POSITION_INDEPENDENT_CODE ON)
set(PRESET_HEADER "${CMAKE_CURRENT_BINARY_DIR}/generated/FactoryPresets.h")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/BuildVersion.h" CONTENT [=[
#pragma once
namespace cs01 {
inline constexpr char pluginVersion[] = "@PROJECT_VERSION@";
}
]=] @ONLY)
set(preset_entries "")
# Append new sounds to preserve the original factory program indices.
set(PRESET_NAMES
    Default Flute Violin Trumpet Clavinet Solo_Synth_Lead Synth_Bass
    Sub_Bass Acid_Bass Warm_Lead PWM_Strings Soft_Organ Bright_Pluck Round_Mallet Noise_Snare
    Square_Lead Pulse_Lead PWM_Lead Resonant_Lead Glide_Lead
    Chip_Sequence Bubble_Sequence Pulse_Sequence Acid_Sequence
    Synth_Kick Synth_Tom Closed_Hi_Hat Open_Hi_Hat
    Laser_Zap Space_Sweep Metallic_Ping Wind_Noise
    Synth_Brass Reed_Organ Wood_Block Cowbell Bubble_Drop Dark_Drone Breath_Lead)
list(LENGTH PRESET_NAMES preset_count)
foreach(preset IN LISTS PRESET_NAMES)
    set(path "${CMAKE_CURRENT_SOURCE_DIR}/resources/presets/${preset}.xml")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    file(READ "${path}" xml)
    string(REPLACE "_" " " display "${preset}")
    string(APPEND preset_entries "{\"${display}\",\"${preset}.xml\",R\"preset(${xml})preset\"},\n")
endforeach()
# file(CONFIGURE) updates the header only when its content changes. Substituting
# the entries once with @ONLY preserves literal XML text inside each preset.
file(CONFIGURE OUTPUT "${PRESET_HEADER}" CONTENT [=[
#pragma once
#include <array>
namespace cs01 {
struct FactoryPreset { const char* name; const char* filename; const char* xml; };
inline constexpr std::array<FactoryPreset,@preset_count@> factoryPresets{{
@preset_entries@}};
}
]=] @ONLY)
add_library(CheapSynth01Core STATIC
    SynthEngine.cpp
    ProgramManager.cpp
    dsp/OutputFir.cpp
    dsp/OutputFirAvx2.cpp
    dsp/OutputFirSimd128.cpp
    dsp/OutputMeter.cpp
    cs01synth/ToneGenerator.cpp
    cs01synth/YM10150.cpp
    cs01synth/NoiseGenerator.cpp
    cs01synth/EGProcessor.cpp
    cs01synth/LFOProcessor.cpp
    cs01synth/MidiProcessor.cpp
    cs01synth/OriginalVCFProcessor.cpp
    cs01synth/ModernVCFProcessor.cpp
    cs01synth/VCAProcessor.cpp
    cs01synth/IG02600BehavioralModel.cpp
    cs01synth/CS01VCFCircuit.cpp
    cs01synth/CS01IIVCFCircuit.cpp
    cs01synth/IG02610BehavioralModel.cpp
    cs01synth/IG05630BehavioralModel.cpp
)
if(MSVC AND CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
    set_source_files_properties(dsp/OutputFirAvx2.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX2;/fp:strict")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set_source_files_properties(dsp/OutputFirAvx2.cpp PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
endif()
if(MSVC)
    set_source_files_properties(dsp/OutputFirSimd128.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set_source_files_properties(dsp/OutputFirSimd128.cpp PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
endif()
set_target_properties(CheapSynth01Core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(CheapSynth01Core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(CheapSynth01Core PRIVATE tinyxml2::tinyxml2)
if(MSVC)
    target_compile_options(CheapSynth01Core PRIVATE /W4)
else()
    target_compile_options(CheapSynth01Core PRIVATE -Wall -Wextra -Wpedantic -Wno-unused-parameter)
endif()

add_executable(CheapSynth01FirBenchmark EXCLUDE_FROM_ALL ../tests/FirBenchmark.cpp)
target_link_libraries(CheapSynth01FirBenchmark PRIVATE CheapSynth01Core)
