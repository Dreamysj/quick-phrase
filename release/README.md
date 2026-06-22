# LightPhrase v0.1.0

> 轻量常用语工具 — 全局热键呼出浮窗，一键输出预设常用语

## 构建信息

| 项目 | 详情 |
|------|------|
| **版本** | 0.1.0 |
| **构建日期** | 2026-06-22 |
| **编译器** | MSVC 19.51.36246.0 (Visual Studio 2026) |
| **C++ 标准** | C++17 |
| **架构** | x64 |
| **构建类型** | Release (`/O2` 优化 + `/MDd` 运行时) |

## 文件说明

| 文件 | 大小 | 说明 |
|------|------|------|
| `LightPhrase.exe` | 8.1 MB | 主程序（静态链接，无需额外运行库） |
| `CHANGELOG.md` | - | 版本更新日志 |
| `README.md` | - | 本说明文件 |

## 静态链接依赖

以下库已静态链接到可执行文件中：

- **wxWidgets 3.3** — GUI 框架
- **spdlog 1.15.2** — 日志库
- **nlohmann/json 3.11.3** — JSON 解析库

## 系统要求

- Windows 10 / Windows 11 (x64)
- 无需安装任何运行时（完全静态链接）

## 运行方式

1. 下载 `LightPhrase.exe`
2. 双击运行
3. 程序在系统托盘驻留，通过全局热键呼出常用语浮窗

## 测试结果

```
test_phrase:   247 断言 / 9 用例   ✅ ALL PASSED
test_storage:   23 断言 / 7 用例   ✅ ALL PASSED
```

## 构建说明

```bat
# 方式一：使用 make.bat（自动设置 VS 环境）
make              # Debug 构建
make release      # Release 构建

# 方式二：手动构建
call "D:\Visual Studio 2026\VC\Auxiliary\Build\vcvars64.bat"
cmake -B build_release -S . -G "Ninja" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL
cmake --build build_release --config Release
```

> **注意**：wxWidgets 预编译库为 Debug 版本（`/MDd` 运行时），因此通过
> `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL` 保持 ABI 兼容，
> 同时使用 `/O2` 进行代码优化。

## 已知局限

- wxWidgets 预编译库仅提供 Debug 版本（`wxmsw33ud`）
- 若需纯 Release 运行时（`/MD`），需先编译 wxWidgets Release 库
