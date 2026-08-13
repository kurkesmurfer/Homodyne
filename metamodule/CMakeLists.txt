cmake_minimum_required(VERSION 3.22)

if(NOT "${METAMODULE_SDK_DIR}" STREQUAL "")
    message("METAMODULE_SDK_DIR set by CMake variable ${METAMODULE_SDK_DIR}")
elseif(DEFINED ENV{METAMODULE_SDK_DIR})
    set(METAMODULE_SDK_DIR "$ENV{METAMODULE_SDK_DIR}")
    message("METAMODULE_SDK_DIR set by environment variable ${METAMODULE_SDK_DIR}")
else()
    set(METAMODULE_SDK_DIR "${CMAKE_CURRENT_LIST_DIR}/../../metamodule-plugin-sdk")
    message("METAMODULE_SDK_DIR set to default: ${METAMODULE_SDK_DIR}")
endif()

if(NOT DEFINED INSTALL_DIR)
    set(INSTALL_DIR ${CMAKE_CURRENT_LIST_DIR}/metamodule-plugins)
endif()

include(${METAMODULE_SDK_DIR}/plugin.cmake)

project(HomodyneMetaModulePlugin
        VERSION 0.1
        DESCRIPTION "Homodyne (Kurkesmurfer) Plugin for MetaModule"
        LANGUAGES   C CXX ASM
)

# Read the release version without mutating the source tree.
file(READ "${CMAKE_CURRENT_LIST_DIR}/plugin.json" _plugin_json)
string(JSON _plugin_version GET "${_plugin_json}" "version")
message("Plugin version: ${_plugin_version}")

add_library(homodyne STATIC)

# Same source files as the VCV build (vcv/Makefile) — DSP cores in dsp/ are
# platform-independent (<cmath> only) and compile unmodified. Panel widget
# code guards all NanoVG-only label/logo drawing behind #ifndef METAMODULE.
set(SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/../vcv)
set(DSP_DIR ${CMAKE_CURRENT_LIST_DIR}/../dsp)

target_sources(homodyne
        PRIVATE
        ${SOURCE_DIR}/plugin.cpp
        ${SOURCE_DIR}/amp.cpp
        ${SOURCE_DIR}/bandf.cpp
        ${SOURCE_DIR}/quadosc.cpp
        ${SOURCE_DIR}/demod.cpp
        ${SOURCE_DIR}/hilbert.cpp
        ${SOURCE_DIR}/polar.cpp
)

target_include_directories(homodyne
        PRIVATE
        ${SOURCE_DIR}
        ${DSP_DIR}
)

set_property(TARGET homodyne PROPERTY CXX_STANDARD 20)

create_plugin(
        SOURCE_LIB homodyne
        PLUGIN_NAME Homodyne
        PLUGIN_JSON ${CMAKE_CURRENT_LIST_DIR}/plugin.json
        SOURCE_ASSETS ${CMAKE_CURRENT_LIST_DIR}/assets
        DESTINATION ${INSTALL_DIR}
)

# Version the output filename for standalone hardware builds. In simulator
# builds, create_plugin() exposes a directory-scoped shared `plugin` target that
# belongs to another built-in plugin and cannot accept commands from here.
# The internal archive dir stays Homodyne/ to match the plugin slug.
if(PROJECT_IS_TOP_LEVEL AND TARGET plugin)
add_custom_command(TARGET plugin POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rename
                ${INSTALL_DIR}/Homodyne.mmplugin
                ${INSTALL_DIR}/Homodyne-v${_plugin_version}.mmplugin
        COMMENT "Versioning plugin: Homodyne-v${_plugin_version}.mmplugin"
        VERBATIM
)
endif()
