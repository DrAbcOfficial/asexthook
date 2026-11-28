cmake_minimum_required(VERSION 3.21)
option(FORMAT_VALIDATION_ONLY "Configure formatting without native dependencies" OFF)
if(FORMAT_VALIDATION_ONLY)
    project(ASExtHookFormat LANGUAGES NONE)
    include(cmake/FormatValidation.cmake)
    return()
endif()
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/metamod/cmake/Platform.cmake"
   OR NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/asext/cmake/SDK.cmake")
    message(FATAL_ERROR "Initialize dependencies with git submodule update --init --recursive.")
endif()
set(METAMOD_SOURCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/metamod")
set(ASEXT_SOURCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/asext")
include("${METAMOD_SOURCE_PATH}/cmake/Platform.cmake")
project(asexthook LANGUAGES C CXX)
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()
include("${METAMOD_SOURCE_PATH}/cmake/Build.cmake")
mmfg_configure_install_layout()
include(cmake/GoldSrcExt.cmake)
add_subdirectory(metamod)
add_subdirectory(asext)

set(ASEXTHOOK_BRIDGE_SOURCES
    src/bridge/asexthook_bridge.h
    src/bridge/asexthook_bridge.cpp
)
if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    list(APPEND ASEXTHOOK_BRIDGE_SOURCES src/bridge/asexthook_bridge_legacy.cpp)
endif()
add_library(asexthook_hook_bridge STATIC ${ASEXTHOOK_BRIDGE_SOURCES})
set_target_properties(asexthook_hook_bridge PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_features(asexthook_hook_bridge PRIVATE cxx_std_20)
target_include_directories(asexthook_hook_bridge PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_definitions(asexthook_hook_bridge PRIVATE WIN32 _WINDOWS _USRDLL _CRT_SECURE_NO_WARNINGS
        $<$<CONFIG:Debug>:_DEBUG> $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_compile_definitions(asexthook_hook_bridge PRIVATE PLATFORM_POSIX LINUX _LINUX
        $<$<CONFIG:Debug>:_DEBUG> $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        target_compile_options(asexthook_hook_bridge PRIVATE -m64 -fno-exceptions -fno-rtti -fvisibility=hidden)
    else()
        target_compile_options(asexthook_hook_bridge PRIVATE -m32 -fno-exceptions -fno-rtti -fvisibility=hidden)
    endif()
endif()
target_link_libraries(asexthook_hook_bridge PUBLIC GoldSrcExt::Headers PRIVATE ASExt::SDK)
mmfg_assign_source_groups(asexthook_hook_bridge)

add_library(asexthook SHARED
    src/angelscript.cpp
    src/angelscript_hooks.h
    src/CASBaseObject.cpp
    src/CASBaseObject.h
    src/CASBinaryStringBuilder.cpp
    src/CASBinaryStringBuilder.h
    src/CASSQLGrid.cpp
    src/CASSQLGrid.h
    src/CASSQLItem.cpp
    src/CASSQLItem.h
    src/CASSQLite.cpp
    src/CASSQLite.h
    src/dll_hook.cpp
    src/dllapi.cpp
    src/dlldef.h
    src/engine_api.cpp
    src/engine_hook.cpp
    src/enginedef.h
    src/extern_hook.h
    src/h_export.cpp
    src/info_name.h
    src/meta_api.cpp
    src/sdk_util.cpp
    src/signatures.h
    src/utility.h
)
mmfg_configure_target(asexthook)
target_compile_features(asexthook PRIVATE cxx_std_20)
target_link_libraries(asexthook PRIVATE ASExt::SDK asexthook_hook_bridge)
if(WIN32)
    target_sources(asexthook PRIVATE src/dllmain.cpp)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        target_link_options(asexthook PRIVATE "/DEF:${CMAKE_CURRENT_SOURCE_DIR}/src/asexthook.def")
    else()
        target_link_options(asexthook PRIVATE "/EXPORT:GiveFnptrsToDll")
    endif()
endif()
if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    mmfg_add_gamedata(asexthook scripts/manifests/asexthook.json)
endif()
mmfg_assign_source_groups(asexthook)
install(FILES assets/plugins.ini.example DESTINATION addons/metamod)
install(DIRECTORY examples/ DESTINATION examples)
install(DIRECTORY docs/ DESTINATION docs)
install(FILES assets/logo.png DESTINATION assets)
install(FILES README.md LICENSE THIRD_PARTY.md DESTINATION .)
install(FILES metamod/LICENSE DESTINATION licenses RENAME metamod-LICENSE)
install(FILES asext/LICENSE DESTINATION licenses RENAME asext-LICENSE)
install(FILES licenses/astemplate-LICENSE DESTINATION licenses)

option(ASEXTHOOK_BUILD_TESTS "Build the plugin ABI smoke test" ON)
if(ASEXTHOOK_BUILD_TESTS)
    enable_testing()
    add_executable(plugin-smoke tests/plugin_smoke.cpp)
    target_compile_features(plugin-smoke PRIVATE cxx_std_17)
    target_include_directories(plugin-smoke PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(plugin-smoke PRIVATE ASExt::SDK GoldSrcExt::Headers ${CMAKE_DL_LIBS})
    if(NOT WIN32)
        target_compile_definitions(plugin-smoke PRIVATE PLATFORM_POSIX LINUX _LINUX)
    endif()
    add_dependencies(plugin-smoke asexthook asext)
    add_test(NAME plugin-smoke COMMAND plugin-smoke "$<TARGET_FILE:asexthook>" "$<TARGET_FILE:asext>")
endif()
include(cmake/FormatValidation.cmake)
