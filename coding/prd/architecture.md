# 轻量常用语工具 架构设计文档

## 技术选型总览

| 维度 | 采纳方案 | 替代方案 | 理由 |
|------|---------|---------|------|
| UI 框架 | **wxWidgets 3.2** | Qt 6, Win32 原生 | 唯一在 40-55MB 内存约束内提供所需 UI 抽象的框架 |
| 构建系统 | **CMake 3.20+** | Premake, Meson | 行业标准，vcpkg 无缝集成 |
| 包管理 | **vcpkg** | Conan, FetchContent | Microsoft 官方，Windows 优先 |
| JSON 解析 | **nlohmann/json** | RapidJSON | 头文件引入，语法直观 |
| 快捷键注册 | **RegisterHotKey + WH_KEYBOARD_LL 降级** | 低级钩子为主 | 简单可靠，冲突时用户自定义 |
| 文本注入 | **SendInput (KEYEVENTF_UNICODE)** | UI Automation, 剪贴板 | 用户要求不碰剪贴板（C-005） |
| 日志 | **spdlog** | 自研 | 用户指定（C-007） |
| 测试 | **Catch2** | Google Test | 头文件引入，适合小项目 |
| 国际化 | 不适用 | - | P2 功能 |
| 更新机制 | 不适用 | - | P0 手动分发 |

---

## ADR-001: UI 框架 — wxWidgets 3.2

| 属性 | 值 |
|------|-----|
| 状态 | 已采纳 |
| 决策日期 | 2026-06-14 |
| 绑定需求 | REQ-001, REQ-002, REQ-003, C-001, C-002, C-004, C-006 |
| 决策者 | AI 建议 → 待人工确认 |

### 背景
项目需要 Windows 10+ 原生浮窗，核心约束：活跃内存 40-55MB（C-001）、热键弹出 < 200ms（C-002）、浮窗含分类标签 + 4×N 网格 + tooltip + 右键菜单 + 托盘集成。

### 决策内容
采用 **wxWidgets 3.2** 作为 UI 框架。

### 替代方案

| 方案 | 优势 | 劣势 | 否决原因 |
|------|------|------|---------|
| Qt 6 | 文档完善，QSS 灵活 | 空载 ~30MB，加上数据后易突破 55MB | 内存余量不足 |
| Win32 原生 | 5-10MB | 手工实现网格/tooltip/右键菜单成本极高 | 开发周期不可接受 |
| WinUI 3 | Fluent Design | 空载 40-80MB | 内存远超预算 |
| **wxWidgets 3.2（采纳）** | 15-25MB，内建所需控件 | 文档不如 Qt 丰富 | - |

### 反转条件
- 实测 wxWidgets 浮窗内存 > 40MB（排除数据）时重新评估 Qt 6
- wxWidgets 在目标 Windows 版本上出现不可修复的兼容性问题时

---

## ADR-002: 构建系统 — CMake + vcpkg

| 属性 | 值 |
|------|-----|
| 状态 | 已采纳 |
| 决策日期 | 2026-06-14 |
| 绑定需求 | C-004, C-006, C-007 |
| 决策者 | AI 建议 → 待人工确认 |

### 决策内容
**CMake 3.20+** + **vcpkg**。vcpkg 提供 wxWidgets、spdlog、nlohmann/json、Catch2 的现成 port。

### 替代方案

| 方案 | 否决原因 |
|------|---------|
| Premake | vcpkg 集成不如 CMake 成熟 |
| Conan | Windows 支持不如 vcpkg 原生 |

### 反转条件
- vcpkg 中关键 port 存在不可接受缺陷且无法 overlay 修复时

---

## ADR-003: 存储 — JSON 文件 + 可自定义路径

| 属性 | 值 |
|------|-----|
| 状态 | 已采纳 |
| 决策日期 | 2026-06-14 |
| 绑定需求 | REQ-005, REQ-006, REQ-007 |
| 决策者 | 用户 |

### 决策内容
单 JSON 文件存储全部数据。**默认路径** `%APPDATA%/LightPhrase/phrases.json`。**P1 支持用户自定义存储路径**——修改后数据迁移或重新加载。Bootstrap 配置（含自定义路径）固定存储在 `%APPDATA%/LightPhrase/config.json`（< 1KB）。

写入策略：先写 `.tmp` 临时文件 → 验证 JSON 合法性 → 原子替换原文件 → 删除临时文件。

### JSON Schema

```json
{
  "version": 1,
  "categories": [
    {
      "id": "c_001",
      "name": "问候语",
      "phrases": [
        { "id": "p_001", "text": "你好，感谢您的来信..." }
      ]
    }
  ],
  "settings": {
    "hotkey_modifiers": 3,
    "hotkey_key": 220,
    "hotkey_enabled": true
  }
}
```

### 替代方案

| 方案 | 否决原因 |
|------|---------|
| SQLite | 不可手工编辑 |
| 注册表 | 不可手工编辑，不可移植 |
| **JSON（采纳）** | 人力可读可改，nlohmann/json 头文件即用 |

### 反转条件
- 条目数 > 10000 且 JSON 解析成为可感知瓶颈时评估 SQLite

---

## ADR-004: 快捷键 + 文本注入 — RegisterHotKey + SendInput

| 属性 | 值 |
|------|-----|
| 状态 | 已采纳 |
| 决策日期 | 2026-06-14 |
| 绑定需求 | REQ-002, REQ-004, C-002, C-003, C-005 |
| 决策者 | AI 建议 → 待人工确认 |

### 决策内容
- 热键注册：`RegisterHotKey` → `WM_HOTKEY` → wxWidgets 消息循环
- 冲突降级：`WH_KEYBOARD_LL` 低级钩子
- 文本注入：`SendInput` + `KEYEVENTF_UNICODE`，逐字符发送，**不碰剪贴板**

### 替代方案

| 方案 | 否决原因 |
|------|---------|
| WH_KEYBOARD_LL 为主 | 复杂，可能被安全软件拦截 |
| 剪贴板 + Ctrl+V | 污染剪贴板，违反 C-005 |
| UI Automation | P0 实现周期不可接受 |

### 反转条件
- SendInput 在两个以上主流应用中文本丢失率 > 5% 时评估 UI Automation 补充
- RegisterHotKey 冲突率 > 20% 时改用低级钩子为主

---

## ADR-005: 浮窗策略 — wxPopupWindow + 失焦关闭

| 属性 | 值 |
|------|-----|
| 状态 | 已采纳 |
| 决策日期 | 2026-06-14 |
| 绑定需求 | REQ-003, C-002 |
| 决策者 | AI 建议 → 待人工确认 |

### 决策内容
`wxPopupWindow`（或 `wxFrame` + `FRAME_NO_TASKBAR | BORDER_NONE`）+ 监听 `wxEVT_KILL_FOCUS` 实现失焦关闭。`wxGridSizer(4, 0, 2, 2)` 实现 4×N 网格，`wxScrolledWindow` 提供滚动。

### 反转条件
- 虚拟桌面/锁屏恢复场景下失焦检测不可靠（误关闭率 > 10%）时增加冗余检测

---

## 模块划分

```
         ┌─────────┐
         │   app   │ (生命周期、组装、单实例)
         └─┬─┬─┬─┬─┘
           │ │ │ │
    ┌──────┘ │ │ └──────┐
    ▼        ▼ ▼        ▼
┌───────┐ ┌──────┐ ┌────────┐ ┌─────────┐
│hotkey │ │  ui  │ │ phrase │ │ storage │
└───────┘ └──┬─┬──┘ └────────┘ └─────────┘
             │ │
        ┌────┘ └────┐
        ▼           ▼
   ┌────────┐  ┌───────┐
   │ input  │  │hotkey │ (只读热键状态)
   └────────┘  └───────┘
```

| 模块 | 职责 | 对外接口 | 依赖 | 对应 REQ |
|------|------|---------|------|---------|
| **app** | 生命周期、模块组装、单实例 | `IApplication` | 全部（通过接口） | REQ-001 |
| **hotkey** | 全局热键注册/自定义/启停 | `IHotkeyService` | 无 | REQ-002, REQ-101, REQ-103 |
| **ui** | 浮窗、托盘、网格、tooltip、右键菜单 | `IUIController` | phrase, input, hotkey（通过接口） | REQ-001/002/003/005/006 |
| **phrase** | 数据模型、CRUD、搜索 | `IPhraseStore` | 无 | REQ-005, REQ-006, REQ-102 |
| **input** | SendInput 文本注入 | `IInputService` | 无 | REQ-004 |
| **storage** | JSON 读写、原子保存 | `IStorageService` | 无 | REQ-007 |

---

## 模块接口定义

### IApplication

| 方法 | 参数 | 返回值 | 说明 |
|------|------|--------|------|
| initialize | - | bool | 创建模块，注册热键，加载数据 |
| run | - | int | 进入主消息循环 |
| shutdown | - | void | 保存数据，注销热键，清理 |
| showMainWindow | - | void | 显示浮窗 |
| hideMainWindow | - | void | 隐藏浮窗 |

### IHotkeyService

| 方法 | 参数 | 返回值 | 说明 |
|------|------|--------|------|
| register | mod, key | bool | 注册全局热键 |
| unregister | - | void | 注销 |
| setHotkey | mod, key | bool | 修改热键 |
| setEnabled | bool | void | 启用/暂停 |
| isEnabled | - | bool | 查询状态 |
| getConfig | - | HotkeyConfig | 获取当前配置 |
| setCallback | fn | void | 触发回调 |

### IUIController

| 方法 | 参数 | 返回值 | 说明 |
|------|------|--------|------|
| showPopup | - | void | 弹出浮窗 |
| hidePopup | - | void | 关闭浮窗 |
| refreshGrid | colId | void | 刷新分类网格 |
| showTrayIcon | - | void | 显示托盘 |
| updateTrayStatus | enabled | void | 更新托盘图标 |

### IPhraseStore

| 方法 | 参数 | 返回值 | 说明 |
|------|------|--------|------|
| getColumns | - | vector\<Column\> | 全部分类 |
| addColumn | name | Column | 新增（上限10） |
| renameColumn | id, name | bool | 重命名 |
| deleteColumn | id | bool | 删除（下限3） |
| getPhrases | colId | vector\<Phrase\> | 分类下条目 |
| addPhrase | colId, text | Phrase | 新增（上限200） |
| updatePhrase | id, text | void | 编辑 |
| deletePhrase | id | void | 删除 |
| searchInColumn | colId, kw | vector\<Phrase\> | 分类内搜索 |
| exportData | - | StoreData | 导出全部数据 |
| importData | StoreData | void | 导入全部数据 |

### IInputService

| 方法 | 参数 | 返回值 | 说明 |
|------|------|--------|------|
| sendText | text | bool | 注入文本到当前焦点窗口 |

### IStorageService

| 方法 | 参数 | 返回值 | 说明 |
|------|------|--------|------|
| load | - | StoreData | 加载 JSON |
| save | StoreData | bool | 原子写入 JSON |
| getFilePath | - | string | 当前数据文件路径 |
| setFilePath | path | bool | 修改数据文件路径（P1） |

---

## 状态归属

| 状态 | 所属 | 读写权限 |
|------|------|---------|
| 热键组合 | hotkey | hotkey 读写，ui 只读 |
| 热键启用 | hotkey | hotkey 读写，ui 只读 |
| 常用语数据 | phrase | phrase 读写，ui/storage 只读 |
| 当前选中分类 | ui | ui 内部 |
| 浮窗可见性 | ui | ui 读写，app 控制 |
| 数据文件路径 | storage | storage 读写 |

---

## 关键数据流

### 流程 1: 呼出→输出（PD-001）
```
Ctrl+Alt+\ → WM_HOTKEY → app → IHotkeyService回调
  → IUIController.showPopup()
  → IPhraseStore.getColumns() / getPhrases() → 渲染网格 [<200ms]
用户点击条目
  → IInputService.sendText(phrase.text) → SendInput Unicode
  → IUIController.hidePopup()
```

### 流程 2: 新增常用语（PD-002）
```
右键菜单"新增" → 文本输入框 → 确认
  → IPhraseStore.addPhrase(colId, text) → 校验上限
  → IUIController.refreshGrid(colId)
  → [退出时] IPhraseStore.exportData() → IStorageService.save()
```

### 流程 3: 启动→托盘（PD-003）
```
app.initialize()
  → IStorageService.load() → IPhraseStore.importData()
  → IHotkeyService.register() → setCallback()
  → IUIController.showTrayIcon() / showPopup()
  → 主循环
```

### 流程 4: 数据持久化（PD-002, 退出）
```
app.shutdown()
  → IPhraseStore.exportData() → StoreData
  → IStorageService.save(data) → tmp文件→验证→原子替换
  → IHotkeyService.unregister()
  → 清理退出
```

---

## 技术风险

| # | 风险 | 程度 | 缓解 | 触发重评估 |
|---|------|------|------|-----------|
| 1 | SendInput 在 UWP/Electron 应用中不可靠 | 中 | P0 兼容性测试矩阵（记事本/Word/Chrome/VS Code） | 两个以上主流应用正确率 < 95% |
| 2 | wxPopupWindow 失焦检测不可靠 | 低 | 双重检测（KillFocus + 全局鼠标位置） | 用户反馈频繁异常关闭 |
| 3 | RegisterHotKey 冲突率高 | 低 | 启动检测 + 即时自定义 + 3 个备选建议 | > 30% 首次启动冲突 |
| 4 | JSON 被手工编辑损坏 | 低 | 加载异常 → 备份损坏文件 → 空数据启动 + 日志告警 | - |

---

## 目录结构（建议）

```
LightPhrase/
├── CMakeLists.txt
├── vcpkg.json
├── src/
│   ├── app/
│   │   ├── Application.h          (IApplication 接口)
│   │   └── ApplicationImpl.cpp
│   ├── hotkey/
│   │   ├── IHotkeyService.h
│   │   └── HotkeyServiceImpl.cpp
│   ├── ui/
│   │   ├── IUIController.h
│   │   ├── MainFrame.cpp
│   │   ├── PhraseGridPanel.cpp
│   │   ├── TrayManager.cpp
│   │   └── ContextMenu.cpp
│   ├── phrase/
│   │   ├── IPhraseStore.h
│   │   ├── PhraseStoreImpl.cpp
│   │   └── Models.h               (Column, Phrase, StoreData)
│   ├── input/
│   │   ├── IInputService.h
│   │   └── InputServiceImpl.cpp
│   └── storage/
│       ├── IStorageService.h
│       └── StorageServiceImpl.cpp
└── tests/
    ├── test_phrase.cpp
    ├── test_storage.cpp
    └── test_hotkey.cpp
```

---

## 文档状态

| 属性 | 值 |
|------|-----|
| 版本 | v0.1 |
| 最后更新 | 2026-06-14 |
| 下一门禁 | G3 — 架构设计完成 |
