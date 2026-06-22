@echo off
REM LightPhrase 构建入口 — 自动设置 VS 2026 环境后编译
REM 用法:
REM   make          → Debug 构建
REM   make release  → Release 构建

set "PROJECT_DIR=%~dp0"

REM ── 加载 VS 2026 编译环境 ──
call "D:\Visual Studio 2026\VC\Auxiliary\Build\vcvars64.bat" > NUL 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] 无法加载 VS 2026 编译环境，请检查 VS 安装路径
    pause
    exit /b 1
)

REM ── 根据参数选择构建类型 ──
if /i "%1"=="release" (
    call "%PROJECT_DIR%build_release.bat"
) else (
    call "%PROJECT_DIR%build.bat"
)
