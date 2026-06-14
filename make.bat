@echo off
REM LightPhrase 构建入口 — 自动设置 VS 2026 环境后编译
set "PROJECT_DIR=%~dp0"
call "D:\Visual Studio 2026\VC\Auxiliary\Build\vcvars64.bat" > NUL 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] 无法加载 VS 2026 编译环境，请检查 VS 安装路径
    pause
    exit /b 1
)
call "%PROJECT_DIR%build.bat"
