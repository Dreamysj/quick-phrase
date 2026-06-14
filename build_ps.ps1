# LightPhrase 构建脚本 (PowerShell)
# 用法: 在项目根目录运行 .\build_ps.ps1

param(
    [switch]$Clean,
    [switch]$SkipVcpkg
)

$ErrorActionPreference = "Stop"

# VS 2026 环境
Write-Host "[1/4] Loading VS 2026 environment..." -ForegroundColor Cyan
& "D:\Visual Studio 2026\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64

# 使用新版 Ninja
$env:PATH = "E:\total_program\program_else\vcpkg\vcpkg\downloads\tools\ninja;" + $env:PATH

if ($Clean) {
    Write-Host "[*] Cleaning build directory..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force build -ErrorAction SilentlyContinue
}

# CMake 配置
Write-Host "[2/4] Configuring CMake..." -ForegroundColor Cyan

$cmakeArgs = @(
    "-B", "build",
    "-S", ".",
    "-DCMAKE_MAKE_PROGRAM=E:/total_program/program_else/vcpkg/vcpkg/downloads/tools/ninja/ninja.exe"
)

if (-not $SkipVcpkg) {
    $env:VCPKG_ROOT = "E:\total_program\program_else\vcpkg\vcpkg"
    $cmakeArgs += "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
    $cmakeArgs += "-DVCPKG_TARGET_TRIPLET=x64-windows-static"
}

& cmake @cmakeArgs
if ($LASTEXITCODE -ne 0) {
    Write-Host "[FAIL] CMake configure failed" -ForegroundColor Red
    exit 1
}

# 编译
Write-Host "[3/4] Building..." -ForegroundColor Cyan
& cmake --build build --config Debug
if ($LASTEXITCODE -ne 0) {
    Write-Host "[FAIL] Build failed" -ForegroundColor Red
    exit 1
}

Write-Host "[4/4] Build SUCCESS!" -ForegroundColor Green
Write-Host "Executable: build\Debug\LightPhrase.exe" -ForegroundColor Green
