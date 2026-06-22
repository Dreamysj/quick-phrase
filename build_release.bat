@echo off
REM ============================================
REM  LightPhrase Release 构建脚本
REM  需先在 VS 2026 Developer Command Prompt 中运行
REM  或使用 make.bat release
REM
REM  说明: wxWidgets 预编译库为 Debug 版本 (/MDd)，
REM  因此 Release 构建通过 CMAKE_MSVC_RUNTIME_LIBRARY
REM  强制使用 Debug 运行时以保持 ABI 兼容，
REM  同时保留 /O2 优化标志。
REM ============================================

echo [LightPhrase] 开始 Release 构建...

set "PROJECT_DIR=%~dp0"

REM ── 清理旧 Release 构建 ──
if exist "%PROJECT_DIR%build_release" (
    echo [1/3] 清理旧 Release 构建目录...
    rmdir /s /q "%PROJECT_DIR%build_release"
) else (
    echo [1/3] 首次 Release 构建...
)

REM ── CMake 配置 ──
echo [2/3] CMake 配置中 (Release + DebugRuntime)...
cmake -B "%PROJECT_DIR%build_release" -S "%PROJECT_DIR%" ^
    -G "Ninja" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL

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
