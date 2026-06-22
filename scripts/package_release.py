#!/usr/bin/env python3
"""
LightPhrase Release 打包脚本
=============================
将构建产物打包为 GitHub Release 标准的 ZIP 文件。

用法:
    python scripts/package_release.py                   # 从 build_release/ 打包
    python scripts/package_release.py --build-dir DIR   # 从指定目录打包
    python scripts/package_release.py --version 0.2.0   # 指定版本号

输出:
    LightPhrase-v0.1.0-x64.zip
"""

import argparse
import shutil
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PROJECT_NAME = "LightPhrase"
VERSION = "0.1.0"


def package(build_dir: str, version: str) -> Path:
    """打包 Release ZIP"""
    build_path = ROOT / build_dir
    release_dir = ROOT / "release"
    release_dir.mkdir(exist_ok=True)

    # 源文件检查
    exe = build_path / f"{PROJECT_NAME}.exe"
    lib = build_path / "lightphrase_core.lib"

    if not exe.exists():
        raise FileNotFoundError(f"{exe} not found — build first: python build.py --release")

    # 复制到 release/
    print(f"Copying {PROJECT_NAME}.exe ({exe.stat().st_size / 1024**2:.1f} MB)...")
    shutil.copy2(exe, release_dir / f"{PROJECT_NAME}.exe")

    if lib.exists():
        print(f"Copying lightphrase_core.lib ({lib.stat().st_size / 1024**2:.1f} MB)...")
        shutil.copy2(lib, release_dir / "lightphrase_core.lib")
    else:
        print("[WARN] lightphrase_core.lib not found — skipping")

    # 创建 ZIP
    zip_name = f"{PROJECT_NAME}-v{version}-x64.zip"
    zip_path = ROOT / zip_name

    print(f"Creating {zip_name}...")
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as zf:
        # EXE
        zf.write(
            release_dir / f"{PROJECT_NAME}.exe",
            f"{PROJECT_NAME}/{PROJECT_NAME}.exe",
        )
        # LIB (if exists)
        if (release_dir / "lightphrase_core.lib").exists():
            zf.write(
                release_dir / "lightphrase_core.lib",
                f"{PROJECT_NAME}/lib/lightphrase_core.lib",
            )
        # 文档
        for doc in ["README.md", "LICENSE"]:
            doc_path = ROOT / doc
            if doc_path.exists():
                zf.write(doc_path, f"{PROJECT_NAME}/{doc}")
        # CHANGELOG
        changelog = release_dir / "CHANGELOG.md"
        if changelog.exists():
            zf.write(changelog, f"{PROJECT_NAME}/CHANGELOG.md")

    size_mb = zip_path.stat().st_size / (1024 * 1024)
    print(f"\n[OK] {zip_name} ({size_mb:.1f} MB)")

    # 验证 ZIP 内容
    print(f"\nZIP contents:")
    with zipfile.ZipFile(zip_path, "r") as zf:
        for info in zf.infolist():
            print(f"  {info.filename:50s} {info.file_size / 1024:7.1f} KB")

    return zip_path


def main():
    parser = argparse.ArgumentParser(
        description="LightPhrase Release 打包工具",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument(
        "--build-dir", default="build_release",
        help="构建输出目录 (default: build_release)",
    )
    parser.add_argument(
        "--version", default=VERSION,
        help=f"版本号 (default: {VERSION})",
    )
    args = parser.parse_args()

    print("=" * 55)
    print(f"  LightPhrase Release Packager")
    print(f"  Version: {args.version}")
    print("=" * 55)

    try:
        zip_path = package(args.build_dir, args.version)
        print(f"\n[OK] Done: {zip_path}")
    except FileNotFoundError as e:
        print(f"\n[ERROR] Error: {e}")
        sys.exit(1)


if __name__ == "__main__":
    main()
