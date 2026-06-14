# ═══════════════════════════════════════════════════════
# LightPhrase 依赖管理
# 第三方库放在 thirdparty/ 目录下，项目自包含
# ═══════════════════════════════════════════════════════

set(LP_THIRDPARTY "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty")
include(FetchContent)

# ── nlohmann/json (header-only) ──
if(NOT TARGET nlohmann_json::nlohmann_json)
    if(EXISTS "${LP_THIRDPARTY}/nlohmann/json.hpp")
        message(STATUS "Using local nlohmann/json")
        add_library(nlohmann_json INTERFACE)
        target_include_directories(nlohmann_json INTERFACE "${LP_THIRDPARTY}")
        add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)
    else()
        FetchContent_Declare(nlohmann_json
            GIT_REPOSITORY https://github.com/nlohmann/json.git
            GIT_TAG v3.11.3)
        FetchContent_MakeAvailable(nlohmann_json)
    endif()
endif()
add_library(lp_nlohmann_json INTERFACE)
target_link_libraries(lp_nlohmann_json INTERFACE nlohmann_json::nlohmann_json)

# ── spdlog ──
if(NOT TARGET spdlog::spdlog)
    if(EXISTS "${LP_THIRDPARTY}/spdlog/CMakeLists.txt")
        message(STATUS "Using local spdlog")
        set(SPDLOG_FMT_EXTERNAL OFF CACHE BOOL "" FORCE)
        add_subdirectory("${LP_THIRDPARTY}/spdlog" "${CMAKE_BINARY_DIR}/spdlog")
    else()
        FetchContent_Declare(spdlog
            GIT_REPOSITORY https://github.com/gabime/spdlog.git
            GIT_TAG v1.14.1)
        set(SPDLOG_FMT_EXTERNAL OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(spdlog)
    endif()
endif()
add_library(lp_spdlog INTERFACE)
target_link_libraries(lp_spdlog INTERFACE spdlog::spdlog)

# ── Catch2 (测试用) ──
if(NOT TARGET Catch2::Catch2WithMain)
    if(EXISTS "${LP_THIRDPARTY}/catch2/CMakeLists.txt")
        message(STATUS "Using local Catch2")
        add_subdirectory("${LP_THIRDPARTY}/catch2" "${CMAKE_BINARY_DIR}/catch2")
    else()
        find_package(Catch2 CONFIG QUIET)
    endif()
endif()

# ── wxWidgets（预编译静态库，MSBuild 构建） ──
set(WX_DIR "${LP_THIRDPARTY}/wxWidgets")
set(WX_LIB_DIR "${WX_DIR}/lib/vc_x64_lib")
set(WX_INCLUDE_DIR "${WX_DIR}/include")
set(WX_SETUP_DIR "${WX_LIB_DIR}/mswud")

if(EXISTS "${WX_LIB_DIR}/wxbase33ud.lib" AND EXISTS "${WX_LIB_DIR}/wxmsw33ud_core.lib")
    message(STATUS "Using pre-built wxWidgets from ${WX_LIB_DIR}")

    add_library(wx::base STATIC IMPORTED)
    set_target_properties(wx::base PROPERTIES
        IMPORTED_LOCATION "${WX_LIB_DIR}/wxbase33ud.lib"
    )

    add_library(wx::core STATIC IMPORTED)
    set_target_properties(wx::core PROPERTIES
        IMPORTED_LOCATION "${WX_LIB_DIR}/wxmsw33ud_core.lib"
    )

    set(WX_INCLUDES "${WX_INCLUDE_DIR}" "${WX_SETUP_DIR}")
    set_target_properties(wx::core wx::base PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${WX_INCLUDE_DIR};${WX_SETUP_DIR}"
    )
    target_link_libraries(wx::core INTERFACE wx::base)
    message(STATUS "wxWidgets imported successfully")
else()
    message(WARNING "wxWidgets pre-built libs not found in ${WX_LIB_DIR}")
endif()

add_library(lp_wxwidgets INTERFACE)
if(TARGET wx::core)
    target_link_libraries(lp_wxwidgets INTERFACE wx::core wx::base)
endif()
