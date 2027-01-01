# Keep the framework-independent target inside the product directory. SDK
# platform settings have already been initialized by the root CMake entry.
add_subdirectory(core)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
if(NOT BUILD_PLUGINS)
    return()
endif()

# Native products share the framework-independent core.
set(formats APP VST3 CLAP)
if(APPLE)
    list(APPEND formats AU)
endif()
if(STANDALONE_ONLY)
    set(formats APP)
elseif(NOT IPLUG2_CLAP_SUPPORTED)
    message(FATAL_ERROR "CLAP SDK missing. Run bash scripts/setup-iplug2.sh")
endif()
include(resources/about/AboutAssets.cmake)
set_source_files_properties(CheapSynth01_UI.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}/about")
iplug_add_plugin(CheapSynth01
    SOURCES
        CheapSynth01.cpp
        CheapSynth01.h
        CheapSynth01_UI.cpp
        KeyboardFocus.cpp
        ui/AboutPanel.h
        ui/PanelControls.h
        ui/OwnedKeyboardControl.h
        ui/EditorUtilities.h
        resources/resource.h
    RESOURCES resources/fonts/Roboto-Regular.ttf
    FORMATS ${formats}
    LINK CheapSynth01Core
    DEFINES _USE_MATH_DEFINES)
if(WIN32)
    foreach(format vst3 clap)
        if(TARGET CheapSynth01-${format})
            target_sources(CheapSynth01-${format} PRIVATE resources/main.rc)
            # Both SDK targets use CheapSynth01 as OUTPUT_NAME. MSVC otherwise
            # races while writing their same-named .lib/.exp and linker PDB.
            set_target_properties(CheapSynth01-${format} PROPERTIES
                ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/link/${format}/$<CONFIG>"
                PDB_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/link/${format}/$<CONFIG>")
        endif()
    endforeach()
endif()

if(APPLE)
    set_source_files_properties(KeyboardFocus.cpp PROPERTIES LANGUAGE OBJCXX)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(CheapSynth01-app PRIVATE LinuxSettings.cpp LinuxStandaloneMain.cpp)
    target_include_directories(CheapSynth01-app PRIVATE "${IPLUG2_DIR}/WDL/swell")
    target_link_options(CheapSynth01-app PRIVATE "-Wl,--wrap=main")
endif()
