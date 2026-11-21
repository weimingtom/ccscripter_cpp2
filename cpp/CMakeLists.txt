cmake_minimum_required(VERSION 3.16)

project(ccscripter_cpp
    VERSION 2.5.0
    DESCRIPTION "CCScripter / Tukuyomi (NScripter engine) portable C++ port"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(MSVC)
    add_compile_options(/W3 /utf-8 /permissive- /EHsc)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
endif()

# -----------------------------------------------------------------------------
# ソース一覧（追加ファイルを自動的に拾う）
# -----------------------------------------------------------------------------
file(GLOB_RECURSE TY_FOUNDATION_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/foundation/*.cpp")
file(GLOB_RECURSE TY_PLATFORM_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/*.cpp")
file(GLOB TY_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE TY_PARSER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Parser/*.cpp")

file(GLOB TY_CORE_SOURCES2 CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

set(TY_ALL_SOURCES
    ${TY_FOUNDATION_SOURCES}
    ${TY_PLATFORM_SOURCES}
    ${TY_CORE_SOURCES}
    ${TY_PARSER_SOURCES}
    
    ${TY_CORE_SOURCES2}
    )

# ツール（FLogMarge など）は個別の実行ファイルにするため core から除外する
list(FILTER TY_ALL_SOURCES EXCLUDE REGEX "/src/tools/")
list(FILTER TY_ALL_SOURCES EXCLUDE REGEX "/src/main\\.cpp$")

add_library(ccscripter_core STATIC ${TY_ALL_SOURCES})
target_include_directories(ccscripter_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/Parser"
    "${CMAKE_CURRENT_SOURCE_DIR}"
    )
target_compile_features(ccscripter_core PUBLIC cxx_std_17)

# -----------------------------------------------------------------------------
# 無頭実行ファイル（ゲームをウインドウなしで走らせる／テスト用）
# -----------------------------------------------------------------------------
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
    add_executable(ccscripter_headless "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
    target_link_libraries(ccscripter_headless PRIVATE ccscripter_core pthread)
endif()

# -----------------------------------------------------------------------------
# テスト
# -----------------------------------------------------------------------------
#enable_testing()
#file(GLOB TY_TEST_SOURCES CONFIGURE_DEPENDS
#    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
#foreach(test_source ${TY_TEST_SOURCES})
#    get_filename_component(test_name ${test_source} NAME_WE)
#    add_executable(${test_name} ${test_source})
#    target_link_libraries(${test_name} PRIVATE ccscripter_core pthread)
#    add_test(NAME ${test_name} COMMAND ${test_name})
#endforeach()

# -----------------------------------------------------------------------------
# ツール
# -----------------------------------------------------------------------------
#file(GLOB TY_TOOL_SOURCES CONFIGURE_DEPENDS
#    "${CMAKE_CURRENT_SOURCE_DIR}/src/tools/*_Main.cpp")
#foreach(tool_source ${TY_TOOL_SOURCES})
#    get_filename_component(tool_name ${tool_source} NAME_WE)
#    add_executable(${tool_name} ${tool_source})
#    target_link_libraries(${tool_name} PRIVATE ccscripter_core pthread)
#endforeach()
