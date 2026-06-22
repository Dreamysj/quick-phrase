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

### 依赖

- Visual Studio 2026 (含 MSVC 19.51+)
- CMake 3.20+
- Ninja (通过 vcpkg 或独立安装)

第三方库已自包含在 `thirdparty/` 目录中：

| 库 | 版本 | 说明 |
|----|------|------|
| wxWidgets | 3.3 | GUI 框架（预编译静态库） |
| spdlog | 1.15.2 | 日志库 |
| nlohmann/json | 3.11.3 | JSON 解析 |
| Catch2 | 3.8.0 | 测试框架 |

### 快速开始

```bash
# Python（推荐，跨平台）
python build.py              # Debug 构建
python build.py --release    # Release 构建
python build.py --release --package   # Release + 打包 ZIP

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

# Release 构建
cmake -B build_release -S . -G "Ninja" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL
cmake --build build_release --config Release

# 运行测试
build_release/test_phrase.exe
build_release/test_storage.exe
```

> **注意**：wxWidgets 预编译库为 Debug 版本（`/MDd` 运行时），因此通过
> `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL` 保持 ABI 兼容，
> 同时使用 `/O2` 进行代码优化。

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
