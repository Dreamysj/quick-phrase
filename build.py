#!/usr/bin/env python3
"""
LightPhrase Build Script (Python)
==================================
跨平台构建入口，支持 Debug/Release 构建、测试运行、Release 打包。

用法:
    python build.py                    # Debug 构建
    python build.py --release          # Release 构建
    python build.py --release --test   # Release 构建 + 运行测试
    python build.py --release --package  # Release 构建 + 打包 ZIP
    python build.py --clean            # 清理构建目录
    python build.py --help             # 显示帮助
"""

import argparse
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

# ── 项目根目录 ──
ROOT = Path(__file__).resolve().parent

# ── 默认配置 ──
VS_VCVARS = r"D:\Visual Studio 2026\VC\Auxiliary\Build\vcvars64.bat"
NINJA_EXE = r"E:\total_program\program_else\vcpkg\vcpkg\downloads\tools\ninja\ninja.exe"
VCPKG_ROOT = r"E:\total_program\program_else\vcpkg\vcpkg"
PROJECT_NAME = "LightPhrase"
VERSION = "0.1.0"


def run(cmd: list, cwd=None, env=None) -> bool:
    """执行命令并实时输出，返回是否成功"""
    print(f"\n  \033[90m$ {' '.join(cmd)}\033[0m")
    proc = subprocess.run(
        cmd,
        cwd=cwd or ROOT,
        env=env or os.environ,
        shell=False,
    )
    return proc.returncode == 0


def get_vs_env() -> dict:
    """通过 vcvars64.bat 获取 VS 编译环境"""
    if not os.path.exists(VS_VCVARS):
        print(f"[WARN] VS vcvars not found at {VS_VCVARS}")
        print("       Using current environment (may fail if MSVC not in PATH)")
        return os.environ.copy()

    print(f"[INFO] Loading VS environment from {VS_VCVARS}")
    output = subprocess.check_output(
        f'call "{VS_VCVARS}" > NUL && set',
        shell=True,
        text=True,
    )
    env = os.environ.copy()
    for line in output.splitlines():
        if "=" in line:
            key, _, value = line.partition("=")
            env[key.strip()] = value.strip()
    return env


def get_ninja_path(env: dict) -> str:
    """获取 Ninja 可执行文件路径"""
    if os.path.exists(NINJA_EXE):
        return NINJA_EXE
    # 尝试从 PATH 找
    for p in env.get("PATH", "").split(os.pathsep):
        ninja = os.path.join(p, "ninja.exe")
        if os.path.exists(ninja):
            return ninja
    return "ninja"  # fallback


def cmake_configure(build_dir: str, build_type: str, env: dict, use_vcpkg: bool = False) -> bool:
    """CMake 配置"""
    build_path = ROOT / build_dir
    ninja = get_ninja_path(env)

    cmake_args = [
        "cmake",
        "-B", str(build_path),
        "-S", str(ROOT),
        "-G", "Ninja",
        f"-DCMAKE_MAKE_PROGRAM={ninja}",
        f"-DCMAKE_BUILD_TYPE={build_type}",
    ]

    if use_vcpkg:
        toolchain = f"{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        if os.path.exists(toolchain):
            cmake_args.append(f"-DCMAKE_TOOLCHAIN_FILE={toolchain}")
            cmake_args.append("-DVCPKG_TARGET_TRIPLET=x64-windows")
            print(f"[INFO] Using vcpkg toolchain: {VCPKG_ROOT}")
        else:
            print(f"[WARN] vcpkg not found at {VCPKG_ROOT}, falling back to local deps")
    elif build_type == "Release":
        # 本地预编译 wxWidgets 为 Debug 版本 (/MDd)，强制使用 Debug 运行时
        cmake_args.append("-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL")

    return run(cmake_args, env=env)


def cmake_build(build_dir: str, build_type: str, env: dict) -> bool:
    """CMake 编译"""
    build_path = ROOT / build_dir
    return run([
        "cmake",
        "--build", str(build_path),
        "--config", build_type,
    ], env=env)


def run_tests(build_dir: str, env: dict) -> bool:
    """运行测试"""
    build_path = ROOT / build_dir
    tests = [
        build_path / "test_phrase.exe",
        build_path / "test_storage.exe",
    ]
    passed = True
    for test in tests:
        if not test.exists():
            print(f"  [WARN] Test not found: {test}")
            continue
        print(f"\n{'─'*50}")
        print(f"  Running: {test.name}")
        print(f"{'─'*50}")
        if not run([str(test)], cwd=build_path, env=env):
            passed = False
    return passed


def clean_builds():
    """清理所有构建目录"""
    for d in ["build", "build_release"]:
        path = ROOT / d
        if path.exists():
            print(f"  Cleaning {d}...")
            shutil.rmtree(path)


def package_release(build_dir: str):
    """打包 Release ZIP"""
    build_path = ROOT / build_dir
    exe = build_path / f"{PROJECT_NAME}.exe"
    lib = build_path / "lightphrase_core.lib"

    if not exe.exists():
        print(f"[ERROR] {exe} not found. Build first.")
        return False

    release_dir = ROOT / "release"
    release_dir.mkdir(exist_ok=True)

    # 复制文件
    print(f"  Copying {PROJECT_NAME}.exe...")
    shutil.copy2(exe, release_dir / f"{PROJECT_NAME}.exe")

    if lib.exists():
        print(f"  Copying lightphrase_core.lib...")
        shutil.copy2(lib, release_dir / "lightphrase_core.lib")

    # 创建 ZIP
    zip_name = f"{PROJECT_NAME}-v{VERSION}-x64.zip"
    zip_path = ROOT / zip_name
    print(f"  Creating {zip_name}...")

    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as zf:
        zf.write(release_dir / f"{PROJECT_NAME}.exe", f"{PROJECT_NAME}/{PROJECT_NAME}.exe")
        if (release_dir / "lightphrase_core.lib").exists():
            zf.write(release_dir / "lightphrase_core.lib", f"{PROJECT_NAME}/lib/lightphrase_core.lib")
        zf.write(ROOT / "README.md", f"{PROJECT_NAME}/README.md")
        zf.write(ROOT / "LICENSE", f"{PROJECT_NAME}/LICENSE")
        zf.write(ROOT / "release" / "CHANGELOG.md", f"{PROJECT_NAME}/CHANGELOG.md")

    size_mb = zip_path.stat().st_size / (1024 * 1024)
    print(f"  [OK] {zip_name} ({size_mb:.1f} MB)")
    return True


def main():
    parser = argparse.ArgumentParser(
        description=f"LightPhrase v{VERSION} Build Script",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python build.py                        # Debug build
  python build.py --release              # Release build
  python build.py --release --test       # Release + tests
  python build.py --release --package    # Release + package ZIP
  python build.py --clean                # Clean all builds
        """,
    )
    parser.add_argument("--release", action="store_true", help="Release build (default: Debug)")
    parser.add_argument("--test", action="store_true", help="Run tests after build")
    parser.add_argument("--package", action="store_true", help="Package release ZIP after build")
    parser.add_argument("--clean", action="store_true", help="Clean build directories before build")
    parser.add_argument("--vcpkg", action="store_true", help="Use vcpkg toolchain for dependencies")
    args = parser.parse_args()

    build_type = "Release" if args.release else "Debug"
    build_dir = "build_release" if args.release else "build"

    print("=" * 60)
    print(f"  LightPhrase v{VERSION} — {build_type} Build")
    print("=" * 60)

    # 清理
    if args.clean:
        print("\n[1/4] Cleaning...")
        clean_builds()

    # VS 环境
    print(f"\n[{'1' if not args.clean else '2'}/4] Loading build environment...")
    env = get_vs_env()

    # CMake 配置
    step = 2 if not args.clean else 3
    print(f"\n[{step}/4] CMake Configure ({build_type})...")
    if not cmake_configure(build_dir, build_type, env, use_vcpkg=args.vcpkg):
        print("[FAIL] CMake configure failed")
        sys.exit(1)

    # 编译
    step += 1
    print(f"\n[{step}/4] Building...")
    if not cmake_build(build_dir, build_type, env):
        print("[FAIL] Build failed")
        sys.exit(1)

    print(f"\n[OK] Build successful!")
    exe = ROOT / build_dir / f"{PROJECT_NAME}.exe"
    size_mb = exe.stat().st_size / (1024 * 1024) if exe.exists() else 0
    print(f"  {PROJECT_NAME}.exe ({size_mb:.1f} MB)")

    # 测试
    if args.test:
        print(f"\n{'─'*60}")
        print("  Running Tests")
        print(f"{'─'*60}")
        if not run_tests(build_dir, env):
            print("\n[FAIL] Some tests failed")
            sys.exit(1)
        print("\n[OK] All tests passed!")

    # 打包
    if args.package:
        print(f"\n{'─'*60}")
        print("  Packaging Release ZIP")
        print(f"{'─'*60}")
        if not package_release(build_dir):
            print("[FAIL] Packaging failed")
            sys.exit(1)


if __name__ == "__main__":
    main()
