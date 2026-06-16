# LightPhrase v0.1.0 Release

## 构建信息

- **项目**: LightPhrase - 轻量常用语工具
- **版本**: 0.1.0
- **构建日期**: 2026-06-16
- **编译器**: MSVC 19.51.36246.0 (Visual Studio 2026)
- **C++ 标准**: C++17
- **架构**: x64
- **构建配置**: Release 优化 (`/O2`) + Debug 运行时 (`/MDd`)

## 文件说明

| 文件 | 说明 | 大小 |
|------|------|------|
| `LightPhrase.exe` | 主程序可执行文件 | 7.8 MB |

## 依赖项（静态链接）

以下库已静态链接到可执行文件中，无需额外安装：

- **wxWidgets 3.3** - GUI 框架
- **spdlog 1.15.2** - 日志库
- **nlohmann/json 3.11.3** - JSON 解析库

## 系统要求

- Windows 10/11 x64
- 无需额外运行时（静态链接）

## 运行方式

双击 `LightPhrase.exe` 即可启动。程序会在系统托盘运行，通过全局热键呼出常用语浮窗。

## 测试结果

```
test_phrase:  247 assertions in 9 test cases - ALL PASSED
test_storage:  23 assertions in 7 test cases - ALL PASSED
```

## 构建说明

- wxWidgets 预编译库为 Debug 版本（`wxmsw33ud`，`/MDd` 运行时）
- 为保证 ABI 兼容，Release 构建通过 `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDebugDLL` 强制使用 Debug 运行时
- 编译器优化仍为 `/O2`，生成代码已优化，仅运行时库为 Debug 版本
