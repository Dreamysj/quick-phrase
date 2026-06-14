@echo off
REM ============================================
REM  LightPhrase 构建脚本
REM  在 VS 2026 Developer Command Prompt 环境中运行
REM  用法: 双击或在 VS Developer Command Prompt 中执行
REM ============================================

echo [LightPhrase] 开始构建...

REM ── 设置环境 ──
set "PROJECT_DIR=%~dp0"
set "VCPKG_ROOT=E:\total_program\program_else\vcpkg\vcpkg"
set "VCPKG_DEFAULT_TRIPLET=x64-windows-static"

REM ── 清理旧构建 ──
if exist "%PROJECT_DIR%build" (
    echo [1/3] 清理旧构建目录...
    rmdir /s /q "%PROJECT_DIR%build"
)

REM ── CMake 配置 ──
echo [2/3] CMake 配置中...
cmake -B "%PROJECT_DIR%build" -S "%PROJECT_DIR%" ^
    -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" ^
    -DVCPKG_TARGET_TRIPLET=%VCPKG_DEFAULT_TRIPLET%

if %ERRORLEVEL% NEQ 0 (
    echo [FAIL] CMake 配置失败
    pause
    exit /b 1
)

REM ── 编译 ──
echo [3/3] 编译中...
cmake --build "%PROJECT_DIR%build" --config Debug

if %ERRORLEVEL% NEQ 0 (
    echo [FAIL] 编译失败
    pause
    exit /b 1
)

echo [OK] 构建成功！
echo 可执行文件: %PROJECT_DIR%build\Debug\LightPhrase.exe
pause
