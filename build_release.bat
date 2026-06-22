@echo off
REM ============================================
REM  LightPhrase Release 构建脚本
REM  需先在 VS 2026 Developer Command Prompt 中运行
REM  或使用 make.bat release
REM
REM  用法:
REM    build_release.bat             本地预编译 wxWidgets 构建
REM    build_release.bat --vcpkg     使用 vcpkg 获取 wxWidgets
REM
REM  本地模式说明:
REM    wxWidgets 预编译库为 Debug 版本 (/MDd)，
REM    因此通过 CMAKE_MSVC_RUNTIME_LIBRARY 强制使用 Debug 运行时
REM    以保持 ABI 兼容，同时保留 /O2 优化标志。
REM
REM  vcpkg 模式说明:
REM    使用 x64-windows 三元组，wxWidgets 为动态库 (/MD)，
REM    无需 CMAKE_MSVC_RUNTIME_LIBRARY 覆盖。
REM ============================================

echo [LightPhrase] 开始 Release 构建...

set "PROJECT_DIR=%~dp0"
set "VCPKG_ROOT=E:\total_program\program_else\vcpkg\vcpkg"

REM ── 清理旧 Release 构建 ──
if exist "%PROJECT_DIR%build_release" (
    echo [1/3] 清理旧 Release 构建目录...
    rmdir /s /q "%PROJECT_DIR%build_release"
) else (
    echo [1/3] 首次 Release 构建...
)

REM ── 判断构建模式 ──
set "VCPKG_ARGS="
set "RUNTIME_ARGS="
if /i "%1"=="--vcpkg" (
    echo [INFO] 使用 vcpkg 工具链: %VCPKG_ROOT%
    set "VCPKG_ARGS=-DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows"
) else (
    echo [INFO] 使用本地预编译 wxWidgets + DebugRuntime (/MDd)
    set "RUNTIME_ARGS=-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL"
)

REM ── CMake 配置 ──
echo [2/3] CMake 配置中 (Release)...
cmake -B "%PROJECT_DIR%build_release" -S "%PROJECT_DIR%" ^
    -G "Ninja" ^
    %VCPKG_ARGS% ^
    %RUNTIME_ARGS% ^
    -DCMAKE_BUILD_TYPE=Release

if %ERRORLEVEL% NEQ 0 (
    echo [FAIL] CMake 配置失败
    pause
    exit /b 1
)

REM ── 编译 ──
echo [3/3] 编译中...
cmake --build "%PROJECT_DIR%build_release" --config Release

if %ERRORLEVEL% NEQ 0 (
    echo [FAIL] 编译失败
    pause
    exit /b 1
)

echo [OK] Release 构建成功！
echo 可执行文件: %PROJECT_DIR%build_release\LightPhrase.exe
pause
