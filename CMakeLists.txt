cmake_minimum_required(VERSION 3.20)
project(LightPhrase VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8 /bigobj)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# ── 依赖 ──
include(cmake/Dependencies.cmake)

# ═══════════════════════════════════════════
# lightphrase_core — 核心库（不依赖 wxWidgets）
# 包含: phrase, storage, hotkey, input
# ═══════════════════════════════════════════

set(CORE_SOURCES
    src/phrase/PhraseStoreImpl.cpp
    src/storage/StorageServiceImpl.cpp
    src/hotkey/HotkeyServiceImpl.cpp
    src/input/InputServiceImpl.cpp
)

set(CORE_HEADERS
    src/phrase/Models.h
    src/phrase/IPhraseStore.h
    src/phrase/PhraseStoreImpl.h
    src/storage/IStorageService.h
    src/storage/StorageServiceImpl.h
    src/hotkey/IHotkeyService.h
    src/hotkey/HotkeyServiceImpl.h
    src/input/IInputService.h
    src/input/InputServiceImpl.h
    src/app/IApplication.h
)

add_library(lightphrase_core STATIC ${CORE_SOURCES} ${CORE_HEADERS})
target_include_directories(lightphrase_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(lightphrase_core PUBLIC lp_spdlog lp_nlohmann_json)

# ═══════════════════════════════════════════
# LightPhrase — 完整可执行文件（依赖 wxWidgets）
# ═══════════════════════════════════════════

if(TARGET wx::core)
    set(APP_SOURCES
        src/main.cpp
        src/app/ApplicationImpl.cpp
        src/ui/MainFrame.cpp
        src/ui/PhraseGridPanel.cpp
        src/ui/TrayManager.cpp
        src/ui/UIControllerImpl.cpp
        src/ui/ContextMenu.cpp
        src/ui/EditDialog.cpp
        src/ui/SettingsDialog.cpp
    )

    set(APP_HEADERS
        src/app/ApplicationImpl.h
        src/ui/IUIController.h
        src/ui/MainFrame.h
        src/ui/PhraseGridPanel.h
        src/ui/TrayManager.h
        src/ui/UIControllerImpl.h
        src/ui/ContextMenu.h
        src/ui/EditDialog.h
        src/ui/SettingsDialog.h
    )

    add_executable(LightPhrase WIN32 ${APP_SOURCES} ${APP_HEADERS}
        src/app_icon.rc)
    target_include_directories(LightPhrase PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(LightPhrase PRIVATE lightphrase_core lp_wxwidgets comctl32 gdiplus rpcrt4)

    if(WIN32)
        set_target_properties(LightPhrase PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()

    message(STATUS "wxWidgets found — building full LightPhrase executable")
else()
    message(WARNING "wxWidgets not found — building core library only")
endif()

# ═══════════════════════════════════════════
# 测试
# ═══════════════════════════════════════════

if(TARGET Catch2::Catch2WithMain)
    enable_testing()

    # test_phrase
    add_executable(test_phrase tests/test_phrase.cpp)
    target_link_libraries(test_phrase PRIVATE lightphrase_core Catch2::Catch2WithMain)
    add_test(NAME phrase COMMAND test_phrase)

    # test_storage
    add_executable(test_storage tests/test_storage.cpp)
    target_link_libraries(test_storage PRIVATE lightphrase_core Catch2::Catch2WithMain)
    add_test(NAME storage COMMAND test_storage)

    message(STATUS "Catch2 found — building tests")
else()
    message(WARNING "Catch2 not found — skipping tests")
endif()
