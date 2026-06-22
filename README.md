# LightPhrase

> 🚀 轻量常用语工具 — 全局热键呼出浮窗，一键输出预设常用语

[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11-lightgrey.svg)](#)

## ✨ 特性

- 🔥 **全局热键** — 任意应用中一键呼出常用语浮窗
- 📋 **分类管理** — 4×2 网格布局，分类滚动切换
- ✏️ **即时编辑** — 右键菜单增删改常用语
- 🎨 **现代 UI** — 蓝色标题栏，自定义应用图标，毛玻璃效果
- 💾 **本地存储** — JSON 文件持久化，数据完全本地
- 🔔 **系统托盘** — 最小化到托盘，后台静默运行
- 📦 **完全自包含** — 静态链接，无需安装任何运行时

## 🖼️ 截图

![screenshot](png/app图标.png)

## 📦 下载

前往 [Releases](../../releases) 页面下载最新版本：

- **`LightPhrase-v0.1.0-x64.zip`** — 解压后双击 `LightPhrase.exe` 即可运行

## 🔧 构建

### 前置准备：获取 wxWidgets

> ⚠️ **wxWidgets 不包含在源码中**（文件过大，约 315 MB），构建前需手动获取。

**方式一：官方预编译包（推荐）**

1. 访问 [wxWidgets 3.3.0 Release](https://github.com/wxWidgets/wxWidgets/releases/tag/v3.3.0)
2. 下载以下文件：
   - `wxMSW-3.3.0_vc14x_x64_Dev.7z` — 开发包（头文件 + 导入库）
   - `wxMSW-3.3.0_vc14x_x64_ReleaseDLL.7z` — 运行时 DLL
3. 解压后，将静态库文件放入以下目录：
   ```
   thirdparty/wxWidgets/lib/vc_x64_lib/
   ├── wxbase33ud.lib        (≈ 71 MB, Debug base)
   └── wxmsw33ud_core.lib    (≈ 244 MB, Debug core)
   ```
4. 头文件已包含在 `thirdparty/wxWidgets/include/` 中，无需额外操作

**方式二：vcpkg**

```bash
# 安装 wxWidgets（动态库 + /MD 运行时）
vcpkg install wxwidgets:x64-windows

# 构建时使用 --vcpkg 标志
python build.py --release --vcpkg
```

### 构建环境

- Visual Studio 2022/2026 (含 MSVC)
- CMake 3.20+
- Ninja

其他依赖已自包含在 `thirdparty/` 中：

| 库 | 版本 | 说明 |
|----|------|------|
| spdlog | 1.15.2 | 日志库 |
| nlohmann/json | 3.11.3 | JSON 解析 |
| Catch2 | 3.8.0 | 测试框架 |

### 快速开始

```bash
# Python（推荐）
python build.py              # Debug 构建
python build.py --release    # Release 构建
python build.py --release --vcpkg --package  # vcpkg 模式 + 打包 ZIP

# Bash (Git Bash / WSL)
./build.sh                   # Debug 构建
./build.sh release           # Release 构建

# Windows 原生
make                          # Debug 构建
make release                  # Release 构建
```

### 手动构建

```bash
# 设置 VS 环境
call "D:\Visual Studio 2026\VC\Auxiliary\Build\vcvars64.bat"

# 本地预编译库模式（需先放置 wxWidgets .lib）
cmake -B build_release -S . -G "Ninja" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL
cmake --build build_release --config Release

# vcpkg 模式
cmake -B build_release -S . -G "Ninja" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=<vcpkg_root>/scripts/buildsystems/vcpkg.cmake \
    -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build_release --config Release

# 运行测试
build_release/test_phrase.exe    # 247 断言 / 9 用例
build_release/test_storage.exe   # 23 断言 / 7 用例
```

> **注意**：本地预编译 wxWidgets 库为 Debug 版本（`/MDd` 运行时），
> 因此 Release 构建通过 `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL`
> 保持 ABI 兼容，同时使用 `/O2` 进行代码优化。
> vcpkg 模式下无需此设置。

## 📁 项目结构

```
LightPhrase/
├── src/                     # 源代码
│   ├── app/                 # 应用生命周期
│   ├── ui/                  # wxWidgets UI 组件
│   ├── phrase/              # 常用语数据模型与存储
│   ├── hotkey/              # 全局热键管理
│   ├── input/               # 文本输入服务
│   ├── storage/             # JSON 文件持久化
│   └── main.cpp             # 入口点
├── tests/                   # Catch2 测试
├── thirdparty/              # 第三方依赖（自包含）
├── cmake/                   # CMake 模块
├── scripts/                 # 构建与打包工具
├── build.py                 # Python 构建脚本
├── build.sh                 # Bash 构建脚本
├── CMakeLists.txt           # CMake 配置
└── README.md
```

## 🧪 测试

```bash
python build.py --test       # 构建并运行测试
# 或直接运行
build_release/test_phrase.exe    # 247 断言 / 9 用例
build_release/test_storage.exe   # 23 断言 / 7 用例
```

## 📄 许可证

[MIT](LICENSE) © 2026 LightPhrase
