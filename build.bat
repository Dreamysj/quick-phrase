@echo off
REM ============================================
REM  LightPhrase Debug 构建脚本
REM  需先在 VS 2026 Developer Command Prompt 中运行
REM  或使用 make.bat 自动设置环境
REM ============================================

echo [LightPhrase] 开始 Debug 构建...

set "PROJECT_DIR=%~dp0"

REM ── CMake 配置 ──
echo [1/2] CMake 配置中 (Debug)...
cmake -B "%PROJECT_DIR%build" -S "%PROJECT_DIR%" ^
    -G "Ninja" ^
    -DCMAKE_BUILD_TYPE=Debug

if %ERRORLEVEL% NEQ 0 (
    echo [FAIL] CMake 配置失败
    pause
    exit /b 1
)

REM ── 编译 ──
echo [2/2] 编译中...
cmake --build "%PROJECT_DIR%build" --config Debug

if %ERRORLEVEL% NEQ 0 (
    echo [FAIL] 编译失败
    pause
    exit /b 1
)

echo [OK] Debug 构建成功！
echo 可执行文件: %PROJECT_DIR%build\LightPhrase.exe
pause
