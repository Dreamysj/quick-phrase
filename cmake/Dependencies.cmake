# ═══════════════════════════════════════════════════════
# LightPhrase 依赖管理
# 优先通过 vcpkg 获取依赖，其次使用 thirdparty/ 本地副本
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

# ── wxWidgets ──
# 方式 1：通过 vcpkg 安装（推荐）
#   vcpkg install wxwidgets:x64-windows
# 方式 2：本地预编译库（thirdparty/wxWidgets/lib/vc_x64_lib/）
#   需自行提供 wxbase33ud.lib 和 wxmsw33ud_core.lib

set(WX_DIR "${LP_THIRDPARTY}/wxWidgets")
set(WX_LIB_DIR "${WX_DIR}/lib/vc_x64_lib")
set(WX_INCLUDE_DIR "${WX_DIR}/include")

# 方案 A：vcpkg（当使用 vcpkg toolchain 时自动生效）
find_package(wxWidgets CONFIG QUIET)
if(TARGET wx::core)
    message(STATUS "wxWidgets found via vcpkg/cmake config")

# 方案 B：本地预编译 Debug 静态库
elseif(EXISTS "${WX_LIB_DIR}/wxbase33ud.lib" AND EXISTS "${WX_LIB_DIR}/wxmsw33ud_core.lib")
    message(STATUS "Using pre-built wxWidgets from ${WX_LIB_DIR}")
    set(WX_SETUP_DIR "${WX_LIB_DIR}/mswud")

    add_library(wx::base STATIC IMPORTED)
    set_target_properties(wx::base PROPERTIES
        IMPORTED_LOCATION "${WX_LIB_DIR}/wxbase33ud.lib"
    )

    add_library(wx::core STATIC IMPORTED)
    set_target_properties(wx::core PROPERTIES
        IMPORTED_LOCATION "${WX_LIB_DIR}/wxmsw33ud_core.lib"
    )

    set_target_properties(wx::core wx::base PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${WX_INCLUDE_DIR};${WX_SETUP_DIR}"
    )
    target_link_libraries(wx::core INTERFACE wx::base)
    message(STATUS "wxWidgets imported from local pre-built libs")

else()
    message(WARNING "wxWidgets not found. Options:")
    message(WARNING "  1) vcpkg install wxwidgets:x64-windows")
    message(WARNING "  2) Place wxbase33ud.lib + wxmsw33ud_core.lib in ${WX_LIB_DIR}")
endif()

add_library(lp_wxwidgets INTERFACE)
if(TARGET wx::core)
    target_link_libraries(lp_wxwidgets INTERFACE wx::core wx::base)
endif()
