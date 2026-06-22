#!/usr/bin/env bash
# ═══════════════════════════════════════════════════════════════
# LightPhrase Build Script (Bash)
# ═══════════════════════════════════════════════════════════════
# 用于 Git Bash / WSL 环境下的构建。
# PowerShell 用户请使用 build.py 或 .bat 脚本。
#
# 用法:
#   ./build.sh                    # Debug 构建
#   ./build.sh release            # Release 构建
#   ./build.sh release --test     # Release + 运行测试
#   ./build.sh release --package  # Release + 打包 ZIP
#   ./build.sh --clean            # 清理构建目录
# ═══════════════════════════════════════════════════════════════

set -euo pipefail

# ── 配置 ──
PROJECT_NAME="LightPhrase"
VERSION="0.1.0"
ROOT="$(cd "$(dirname "$0")" && pwd)"
VS_VCVARS="D:\\Visual Studio 2026\\VC\\Auxiliary\\Build\\vcvars64.bat"
NINJA_EXE="E:\\total_program\\program_else\\vcpkg\\vcpkg\\downloads\\tools\\ninja\\ninja.exe"
VCPKG_ROOT="E:\\total_program\\program_else\\vcpkg\\vcpkg"

# ── 颜色 ──
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# ── 参数解析 ──
BUILD_TYPE="Debug"
BUILD_DIR="build"
RUN_TESTS=false
DO_PACKAGE=false
DO_CLEAN=false
USE_VCPKG=false

for arg in "$@"; do
    case "$arg" in
        release) BUILD_TYPE="Release"; BUILD_DIR="build_release" ;;
        --vcpkg) USE_VCPKG=true ;;
        --test)  RUN_TESTS=true ;;
        --package) DO_PACKAGE=true ;;
        --clean) DO_CLEAN=true ;;
        --help|-h)
            echo "Usage: $0 [release] [--vcpkg] [--test] [--package] [--clean]"
            exit 0
            ;;
    esac
done

# ── 标题 ──
echo -e "${CYAN}============================================================${NC}"
echo -e "${CYAN}  ${PROJECT_NAME} v${VERSION} — ${BUILD_TYPE} Build${NC}"
echo -e "${CYAN}============================================================${NC}"

# ── 清理 ──
if [ "$DO_CLEAN" = true ]; then
    echo -e "\n${YELLOW}[1/4] Cleaning build directories...${NC}"
    rm -rf "$ROOT/build" "$ROOT/build_release"
fi

# ── VS 环境 ──
echo -e "\n${YELLOW}[2/4] Loading VS build environment...${NC}"
if [ -f "$(cygpath -u "$VS_VCVARS" 2>/dev/null || echo "$VS_VCVARS")" ]; then
    VS_PATH=$(cmd.exe //c "call \"$VS_VCVARS\" > NUL 2>&1 && echo %PATH%" 2>/dev/null || true)
    if [ -n "$VS_PATH" ]; then
        export PATH="$VS_PATH:$PATH"
    fi
else
    echo -e "  ${YELLOW}[WARN] VS vcvars not found — using current environment${NC}"
fi

# ── CMake 配置 ──
echo -e "\n${YELLOW}[3/4] CMake Configure (${BUILD_TYPE})...${NC}"

CMAKE_ARGS=(
    -B "$ROOT/$BUILD_DIR"
    -S "$ROOT"
    -G "Ninja"
    "-DCMAKE_BUILD_TYPE=${BUILD_TYPE}"
)

if [ "$USE_VCPKG" = true ]; then
    VCPKG_TOOLCHAIN="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
    CMAKE_ARGS+=("-DCMAKE_TOOLCHAIN_FILE=$VCPKG_TOOLCHAIN")
    CMAKE_ARGS+=("-DVCPKG_TARGET_TRIPLET=x64-windows")
    echo -e "  [INFO] Using vcpkg toolchain: $VCPKG_ROOT"
elif [ "$BUILD_TYPE" = "Release" ]; then
    CMAKE_ARGS+=("-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL")
fi

cmake "${CMAKE_ARGS[@]}"
echo -e "  ${GREEN}[OK]${NC} CMake configure done"

# ── 编译 ──
echo -e "\n${YELLOW}[4/4] Building...${NC}"
cmake --build "$ROOT/$BUILD_DIR" --config "$BUILD_TYPE"

EXE="$ROOT/$BUILD_DIR/${PROJECT_NAME}.exe"
if [ -f "$EXE" ]; then
    SIZE=$(du -h "$EXE" | cut -f1)
    echo -e "\n${GREEN}[OK] Build successful!${NC}"
    echo -e "  ${PROJECT_NAME}.exe (${SIZE})"
else
    echo -e "\n${RED}[FAIL] Build failed${NC}"
    exit 1
fi

# ── 测试 ──
if [ "$RUN_TESTS" = true ]; then
    echo -e "\n${CYAN}────────────────────────────────────────────${NC}"
    echo -e "${CYAN}  Running Tests${NC}"
    echo -e "${CYAN}────────────────────────────────────────────${NC}"

    FAILED=0
    for test in test_phrase.exe test_storage.exe; do
        TEST_PATH="$ROOT/$BUILD_DIR/$test"
        if [ -f "$TEST_PATH" ]; then
            echo -e "\n  Running: $test"
            "$TEST_PATH" || FAILED=$((FAILED + 1))
        fi
    done

    if [ $FAILED -eq 0 ]; then
        echo -e "\n${GREEN}[OK] All tests passed!${NC}"
    else
        echo -e "\n${RED}[FAIL] ${FAILED} test(s) failed${NC}"
        exit 1
    fi
fi

# ── 打包 ──
if [ "$DO_PACKAGE" = true ]; then
    echo -e "\n${CYAN}────────────────────────────────────────────${NC}"
    echo -e "${CYAN}  Packaging Release ZIP${NC}"
    echo -e "${CYAN}────────────────────────────────────────────${NC}"

    RELEASE_DIR="$ROOT/release"
    mkdir -p "$RELEASE_DIR"
    ZIP_NAME="${PROJECT_NAME}-v${VERSION}-x64.zip"

    cp "$ROOT/$BUILD_DIR/${PROJECT_NAME}.exe" "$RELEASE_DIR/"
    [ -f "$ROOT/$BUILD_DIR/lightphrase_core.lib" ] && \
        cp "$ROOT/$BUILD_DIR/lightphrase_core.lib" "$RELEASE_DIR/"

    cd "$ROOT"
    if command -v zip &> /dev/null; then
        rm -f "$ZIP_NAME"
        zip -q -r "$ZIP_NAME" \
            "release/${PROJECT_NAME}.exe" \
            "release/lightphrase_core.lib" \
            "README.md" "LICENSE" "release/CHANGELOG.md"
        SIZE=$(du -h "$ZIP_NAME" | cut -f1)
        echo -e "  ${GREEN}[OK]${NC} ${ZIP_NAME} (${SIZE})"
    else
        echo -e "  ${YELLOW}[WARN]${NC} 'zip' command not found — skipping ZIP creation"
        echo -e "  Files copied to release/ directory"
    fi
fi
