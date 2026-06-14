# 轻量常用语工具 任务拆解计划

## 任务依赖图

```
TASK-001 (搭建: CMake + vcpkg + wxWidgets 骨架)
  ↓
TASK-002 (实现: 数据模型 + 全部接口定义)
  ↓
 ┌────────────┬────────────┬────────────┐
 ▼            ▼            ▼            ▼
TASK-003     TASK-004     TASK-005     (可并行)
(phrase)     (storage)    (hotkey+input)
  │            │            │
 └────────────┴────────────┘
               ↓
          TASK-006 (ui: 浮窗框架 + 托盘)
               ↓
          TASK-007 (ui: 交互完善)
               ↓
          TASK-008 (app: 集成组装)
               ↓
          TASK-009 (验证: 集成测试 + 性能调优)
```

**关键路径**: TASK-001 → TASK-002 → TASK-005 → TASK-006 → TASK-007 → TASK-008 → TASK-009

**并行机会**: TASK-003、TASK-004、TASK-005 在 TASK-002 完成后可同时开工

---

## P0 批次 (v0.1 MVP) — 9 个任务

| 序号 | TASK-ID | 标题 | 类型 | 模块 | 可并行 | 预估 |
|------|---------|------|------|------|--------|------|
| 1 | TASK-001 | 项目脚手架搭建 | 搭建 | app | 否 | 1 次 |
| 2 | TASK-002 | 数据模型与接口定义 | 实现 | 全部 | 否 | 1 次 |
| 3 | TASK-003 | phrase 模块实现 | 实现 | phrase | TASK-004, TASK-005 | 1 次 |
| 4 | TASK-004 | storage 模块实现 | 实现 | storage | TASK-003, TASK-005 | 1 次 |
| 5 | TASK-005 | hotkey + input 模块实现 | 实现 | hotkey, input | TASK-003, TASK-004 | 1 次 |
| 6 | TASK-006 | ui 模块 — 浮窗框架 + 托盘 | 实现 | ui | 否 | 2 次 |
| 7 | TASK-007 | ui 模块 — 交互完善 | 实现 | ui | 否 | 1 次 |
| 8 | TASK-008 | app 模块集成 | 集成 | app | 否 | 1 次 |
| 9 | TASK-009 | 集成测试与性能调优 | 验证 | 全部 | 否 | 1 次 |

---

## TASK-001: 项目脚手架搭建

| 属性 | 值 |
|------|-----|
| 类型 | 搭建 |
| 优先级 | P0 |
| 所属模块 | app（基础设施） |
| 依赖任务 | 无 |
| 可并行 | 否 |
| 关联 REQ | 全部 |
| 关联 ADR | ADR-001, ADR-002 |
| 预估 | 1 次 AI 对话 |

### 输入状态
空白项目。需要从零创建构建系统。

### 任务描述
搭建 CMake 3.20+ 项目骨架，配置 vcpkg 清单引入 wxWidgets、spdlog、nlohmann/json、Catch2 四个依赖库。创建 `src/` 和 `tests/` 目录结构，编写最小化的 `main.cpp`（初始化 wxWidgets→显示空窗口→进入消息循环）以验证构建链路通畅。

### 产出物
- [ ] `CMakeLists.txt`（根级 + 各模块子目录）
- [ ] `vcpkg.json`（含 wxWidgets, spdlog, nlohmann-json, Catch2）
- [ ] `src/main.cpp`（最小可运行 wxWidgets 骨架）
- [ ] `.gitignore`（忽略 build/、vcpkg_installed/）

### 完成标准
- [ ] `cmake --build build` 成功（0 error, 0 warning）
- [ ] 运行 exe 弹出空白 wxWidgets 窗口，关闭后进程正常退出
- [ ] vcpkg 自动下载所有依赖

### 验证方式

| 方式 | 具体操作 | 通过标准 |
|------|---------|---------|
| 自动化 | `cmake -B build -S . && cmake --build build` | 编译 0 error |
| 手动 | 运行 `build/Debug/LightPhrase.exe` | 空白窗口弹出，关闭正常退出 |

### 注意事项
- wxWidgets 在 vcpkg 中需要选择 triplet（建议 `x64-windows-static` 以减少 DLL 依赖）
- spdlog 建议使用 header-only 模式（`spdlog[h]`）

---

## TASK-002: 数据模型与接口定义

| 属性 | 值 |
|------|-----|
| 类型 | 实现 |
| 优先级 | P0 |
| 所属模块 | 全部（跨模块接口） |
| 依赖任务 | TASK-001 |
| 可并行 | 否 |
| 关联 REQ | REQ-001~007 |
| 关联 ADR | ADR-001, ADR-003, ADR-004, ADR-005 |
| 预估 | 1 次 AI 对话 |

### 输入状态
项目骨架可编译运行。需要定义模块间契约。

### 任务描述
定义项目的数据结构（`Column`, `Phrase`, `StoreData`, `HotkeyConfig`）和六个模块的纯虚接口（`IApplication`, `IHotkeyService`, `IUIController`, `IPhraseStore`, `IInputService`, `IStorageService`）。接口声明放在各模块的公共头文件中，不包含实现代码。数据结构放在 `phrase/Models.h` 中。

### 产出物
- [ ] `src/phrase/Models.h` — Column, Phrase, StoreData, HotkeyConfig 结构体
- [ ] `src/app/IApplication.h`
- [ ] `src/hotkey/IHotkeyService.h`
- [ ] `src/ui/IUIController.h`
- [ ] `src/phrase/IPhraseStore.h`
- [ ] `src/input/IInputService.h`
- [ ] `src/storage/IStorageService.h`

### 完成标准
- [ ] 所有接口头文件可独立编译（`#include` 后不报错）
- [ ] 接口间引用不产生循环依赖（可拓扑排序）
- [ ] `Models.h` 中 `StoreData` 包含 categories（vector\<Column\>）和 settings 字段

### 验证方式

| 方式 | 具体操作 | 通过标准 |
|------|---------|---------|
| 自动化 | 为每个接口头文件编写 `#include` 测试 `.cpp` → 编译 | 全部编译通过 |

---

## TASK-003: phrase 模块实现

| 属性 | 值 |
|------|-----|
| 类型 | 实现 |
| 优先级 | P0 |
| 所属模块 | phrase |
| 依赖任务 | TASK-002 |
| 可并行 | 可与 TASK-004, TASK-005 并行 |
| 关联 REQ | REQ-005, REQ-006, REQ-102 |
| 关联 ADR | ADR-003 |
| 预估 | 1 次 AI 对话 |

### 输入状态
`IPhraseStore` 接口和 `Models.h` 已定义。

### 任务描述
实现 `PhraseStoreImpl`：分类管理（增删改，3~10 限制）、常用语 CRUD（增删改，200 条/分类上限）、分类内简单子串搜索（`searchInColumn`）。编写 Catch2 单元测试覆盖核心逻辑和边界条件。

### 产出物
- [ ] `src/phrase/PhraseStoreImpl.h` + `.cpp`
- [ ] `tests/test_phrase.cpp`

### 完成标准
- [ ] 新增/编辑/删除分类：3~10 限制生效
- [ ] 新增/编辑/删除常用语：200 条上限生效
- [ ] 搜索：子串匹配，空关键词返回全部
- [ ] 单元测试全部通过（≥ 10 个测试用例）

### 验证方式

| 方式 | 具体操作 | 通过标准 |
|------|---------|---------|
| 自动化 | `ctest -R phrase` | 全部测试通过 |

---

## TASK-004: storage 模块实现

| 属性 | 值 |
|------|-----|
| 类型 | 实现 |
| 优先级 | P0 |
| 所属模块 | storage |
| 依赖任务 | TASK-002 |
| 可并行 | 可与 TASK-003, TASK-005 并行 |
| 关联 REQ | REQ-007 |
| 关联 ADR | ADR-003 |
| 预估 | 1 次 AI 对话 |

### 输入状态
`IStorageService` 接口、`Models.h`（StoreData）已定义。

### 任务描述
实现 `StorageServiceImpl`：从默认路径 `%APPDATA%/LightPhrase/phrases.json` 加载/保存数据。保存采用"先写 `.tmp`→验证 JSON→原子替换"策略。加载失败时备份损坏文件并以空数据启动。编写 Catch2 单元测试（使用临时目录）。

### 产出物
- [ ] `src/storage/StorageServiceImpl.h` + `.cpp`
- [ ] `tests/test_storage.cpp`

### 完成标准
- [ ] 保存→重新加载：数据完整一致
- [ ] 文件不存在时返回空 StoreData 而非崩溃
- [ ] JSON 格式损坏时备份原文件并返回空数据
- [ ] 原子写入：写入中途崩溃不损坏原有数据
- [ ] 单元测试全部通过

### 验证方式

| 方式 | 具体操作 | 通过标准 |
|------|---------|---------|
| 自动化 | `ctest -R storage` | 全部测试通过 |
| 半自动 | 手动删除/损坏 JSON 文件后启动 | 不崩溃，可正常使用 |

---

## TASK-005: hotkey + input 模块实现

| 属性 | 值 |
|------|-----|
| 类型 | 实现 |
| 优先级 | P0 |
| 所属模块 | hotkey, input |
| 依赖任务 | TASK-002 |
| 可并行 | 可与 TASK-003, TASK-004 并行 |
| 关联 REQ | REQ-002, REQ-004, C-002, C-003, C-005 |
| 关联 ADR | ADR-004 |
| 预估 | 1 次 AI 对话 |

### 输入状态
`IHotkeyService`、`IInputService` 接口已定义。

### 任务描述
实现 `HotkeyServiceImpl`：通过 Win32 `RegisterHotKey` 注册 `Ctrl+Alt+\`，在 `WM_HOTKEY` 中触发回调。注册失败时返回 false 供上层处理。支持 `setHotkey`（先 unregister 再 register）、`setEnabled`（暂停时不响应回调）。

实现 `InputServiceImpl`：通过 `SendInput` + `KEYEVENTF_UNICODE` 逐字符注入文本。不触碰剪贴板。

### 产出物
- [ ] `src/hotkey/HotkeyServiceImpl.h` + `.cpp`
- [ ] `src/input/InputServiceImpl.h` + `.cpp`

### 完成标准
- [ ] 注册 `Ctrl+Alt+\` 后，在任意应用中按下能触发回调
- [ ] `setEnabled(false)` 后热键不响应
- [ ] 文本注入后在记事本中正确显示（含中英文、符号、换行）
- [ ] 文本注入前后剪贴板内容不变

### 验证方式

| 方式 | 具体操作 | 通过标准 |
|------|---------|---------|
| 半自动 | 运行测试 exe → 按 Ctrl+Alt+\ → 检查回调日志 | 正确触发 |
| 手动 | 复制文字到剪贴板 → 触发文本注入 → Ctrl+V 验证 | 剪贴板不变 |
| 手动 | 在记事本/Word/Chrome 中测试文本注入 | 正确输出 |

---

## TASK-006: ui 模块 — 浮窗框架 + 托盘

| 属性 | 值 |
|------|-----|
| 类型 | 实现 |
| 优先级 | P0 |
| 所属模块 | ui |
| 依赖任务 | TASK-002, TASK-005 |
| 可并行 | 否 |
| 关联 REQ | REQ-001, REQ-002, REQ-003 |
| 关联 ADR | ADR-001, ADR-005 |
| 预估 | 2 次 AI 对话 |

### 输入状态
接口已定义，hotkey 和 input 模块可工作。

### 任务描述
实现浮窗主框架：`wxPopupWindow`（或 `wxFrame` + `FRAME_NO_TASKBAR | BORDER_NONE`），失焦自动关闭。分类标签栏（Tab 式，默认 3 个分类标签 + "+" 按钮）。条目区域使用 `wxScrolledWindow` 包裹 `wxGridSizer(4, 0, 2, 2)`，每行 4 个。

实现系统托盘：`wxTaskBarIcon`，左键恢复浮窗，右键菜单（显示主界面/退出）。托盘图标状态随热键启用/暂停变化。

对接 `IHotkeyService` 回调 → `IUIController.showPopup()`。对接 `IPhraseStore` 获取分类和条目。

### 产出物
- [ ] `src/ui/MainFrame.h` + `.cpp`（浮窗主窗口）
- [ ] `src/ui/PhraseGridPanel.h` + `.cpp`（网格面板）
- [ ] `src/ui/TrayManager.h` + `.cpp`（托盘管理）
- [ ] `src/ui/UIControllerImpl.h` + `.cpp`（对接接口）

### 完成标准
- [ ] 浮窗弹出，分类标签可见，分类可点击切换
- [ ] 网格每行 4 个条目，超出可滚动
- [ ] 浮窗失焦自动关闭
- [ ] 关闭窗口 → 缩入托盘 → 左键恢复
- [ ] 托盘右键菜单含"显示主界面"和"退出"
- [ ] "退出"后进程终止

### 验证方式

| 方式 | 具体操作 | 通过标准 |
|------|---------|---------|
| 手动 | 运行 → 浮窗弹出 → 点击窗外 → 关闭 → 托盘恢复 | 全部正常 |

### 注意事项
- `wxPopupWindow` 在不同 Windows 版本上行为可能不同，需在 Win10/Win11 上实测
- 浮窗弹出位置默认屏幕中央，需计算窗口尺寸后定位
- 托盘图标需要 `.ico` 资源文件

---

## TASK-007: ui 模块 — 交互完善

| 属性 | 值 |
|------|-----|
| 类型 | 实现 |
| 优先级 | P0 |
| 所属模块 | ui |
| 依赖任务 | TASK-006, TASK-003 |
| 可并行 | 否 |
| 关联 REQ | REQ-003, REQ-005, REQ-006 |
| 关联 ADR | ADR-001, ADR-005 |
| 预估 | 1 次 AI 对话 |

### 输入状态
浮窗框架可显示，phrase 模块可提供数据。

### 任务描述
实现 hover tooltip（条目文本截断 + `wxToolTip` 显示全文）、右键上下文菜单（查看全部文字/编辑/删除/取消）。实现编辑对话框（`wxTextCtrl` 多行文本框，预填原文）。实现分类管理对话框（重命名/删除确认）。

整合条目点击事件 → 调用 `IInputService.sendText()` → 关闭浮窗。

### 产出物
- [ ] `src/ui/ContextMenu.h` + `.cpp`
- [ ] `src/ui/EditDialog.h` + `.cpp`
- [ ] `src/ui/CategoryManager.h` + `.cpp`
- [ ] 更新 `PhraseGridPanel`（tooltip + 点击/右键事件绑定）

### 完成标准
- [ ] 鼠标悬浮过长条目时 tooltip 显示全文
- [ ] 右键菜单四项功能均可点击（查看/编辑/删除/取消）
- [ ] 编辑对话框预填原文，修改后保存生效
- [ ] 删除弹出确认提示
- [ ] 点击条目后文本注入 + 浮窗关闭
- [ ] 分类可新增（"+"按钮）/重命名/删除（3~10 限制）

### 验证方式

| 方式 | 具体操作 | 通过标准 |
|------|---------|---------|
| 手动 | 悬浮条目 → 检查 tooltip | 全文显示 |
| 手动 | 右键 → 编辑 → 修改文本 → 保存 → 确认生效 | 修改后重启仍有效 |
| 手动 | 右键 → 删除 → 确认 → 条目消失 | 重启后仍消失 |

---

## TASK-008: app 模块集成

| 属性 | 值 |
|------|-----|
| 类型 | 集成 |
| 优先级 | P0 |
| 所属模块 | app |
| 依赖任务 | TASK-003, TASK-004, TASK-005, TASK-007 |
| 可并行 | 否 |
| 关联 REQ | REQ-001 |
| 关联 ADR | ADR-001~005 |
| 预估 | 1 次 AI 对话 |

### 输入状态
所有 5 个功能模块已完成并可独立工作。

### 任务描述
实现 `ApplicationImpl`：在 `initialize()` 中创建各模块实例（依赖注入），调用 `IStorageService.load()` → `IPhraseStore.importData()` → `IHotkeyService.register()` → `IUIController.showTrayIcon()`。在 `shutdown()` 中 `IPhraseStore.exportData()` → `IStorageService.save()` → `IHotkeyService.unregister()`。

实现单实例检查（`CreateMutex` 检测已有实例 → 恢复已有实例窗口）。

更新 `main.cpp` 入口：创建 `ApplicationImpl` → `initialize()` → `run()`。

### 产出物
- [ ] `src/app/ApplicationImpl.h` + `.cpp`
- [ ] 更新 `src/main.cpp`

### 完成标准
- [ ] 启动 → 加载数据 → 注册热键 → 显示托盘 → 显示浮窗
- [ ] 已有实例运行时再次启动，恢复已有实例而非创建新实例
- [ ] 退出 → 保存数据 → 注销热键 → 进程终止
- [ ] spdlog 日志写入 `%APPDATA%/LightPhrase/app.log`，包含启动/退出/异常信息

### 验证方式

| 方式 | 具体操作 | 通过标准 |
|------|---------|---------|
| 手动 | 启动 App → 检查托盘/热键 → 退出 → 重启 → 检查数据完整性 | 全链路正常 |
| 手动 | 不退出 → 再次运行 exe → 检查是否恢复已有实例 | 不启动第二个窗口 |
| 半自动 | 检查日志文件 | 含启动/退出记录 |

---

## TASK-009: 集成测试与性能调优

| 属性 | 值 |
|------|-----|
| 类型 | 验证 |
| 优先级 | P0 |
| 所属模块 | 全部 |
| 依赖任务 | TASK-008 |
| 可并行 | 否 |
| 关联 REQ | 全部 P0 REQ |
| 关联 ADR | ADR-001, ADR-004, ADR-005 |
| 预估 | 1 次 AI 对话 |

### 输入状态
完整 App 可运行。

### 任务描述
对 P0 所有完成标准进行逐项验证。重点：内存占用测量（任务管理器）、热键延迟测量（代码计时）、文本注入兼容性测试（记事本/Word/Chrome/VS Code/QQ输入框）、长时间运行稳定性（8h 无崩溃）。

发现问题 → 修复 → 重新验证。

### 产出物
- [ ] `docs/verification-report.md`（验证结果记录）
- [ ] 性能调优后的源代码修改

### 完成标准
- [ ] 后台托盘态内存 20-30MB
- [ ] 浮窗激活态内存 40-55MB
- [ ] 热键弹出延迟 < 200ms
- [ ] 文本注入在 5 种以上主流应用中都正确输出
- [ ] 8 小时运行无崩溃
- [ ] 所有 P0 完成标准逐项通过

### 验证方式

| 方式 | 具体操作 | 通过标准 |
|------|---------|---------|
| 半自动 | 任务管理器持续监控内存 | 符合内存约束 |
| 半自动 | 代码内嵌入热键→浮窗显示耗时日志 | < 200ms |
| 手动 | 在记事本/Word/Chrome/VS Code/QQ 测试注入 | 全部正常 |

---

## P1 批次 (v0.5 可用)

| 序号 | TASK-ID | 标题 | 类型 | 模块 | 依赖 | 预估 |
|------|---------|------|------|------|------|------|
| 10 | TASK-101 | 快捷键自定义设置界面 | 实现 | ui, hotkey | TASK-008 | 1 次 |
| 11 | TASK-102 | 分类内搜索功能 | 实现 | ui, phrase | TASK-007 | 1 次 |
| 12 | TASK-103 | 快捷键启用/暂停切换 | 实现 | ui, hotkey | TASK-008 | 1 次 |
| 13 | TASK-104 | 数据文件路径自定义 | 实现 | ui, storage | TASK-008 | 1 次 |

## P2 批次 (v1.0) — 仅列表

| TASK-ID | 标题 | 类型 | 关联 REQ |
|------|------|------|------|
| TASK-201 | 常用语导入/导出 | 实现 | REQ-201 |
| TASK-202 | 条目拖拽排序 | 实现 | REQ-202 |
| TASK-203 | 多语言界面框架 | 搭建 | REQ-203 |

## P3 批次 — 仅列表

| TASK-ID | 标题 |
|------|------|
| TASK-301 | 跨分类全局搜索 |
| TASK-302 | 单条常用语独立快捷键绑定 |
| TASK-303 | 云同步 |

---

## 验证方式汇总

| TASK-ID | 验证方式 | 通过标准 |
|---------|---------|---------|
| TASK-001 | 自动化 | cmake build 0 error |
| TASK-002 | 自动化 | 接口头文件独立编译通过 |
| TASK-003 | 自动化 | Catch2 单元测试 ≥ 10 用例全部通过 |
| TASK-004 | 自动化 | Catch2 单元测试全部通过 |
| TASK-005 | 手动 + 半自动 | 热键触发 + 文本注入正确 + 剪贴板不变 |
| TASK-006 | 手动 | 浮窗弹出/关闭/托盘行为正常 |
| TASK-007 | 手动 | tooltip/右键/编辑/分类管理全部正常 |
| TASK-008 | 手动 + 半自动 | 全链路正常 + 单实例 + 日志输出 |
| TASK-009 | 半自动 + 手动 | 内存/延迟达标 + 5 种应用兼容 + 8h 稳定 |

**自动化比例**: P0 中 3/9 任务为自动化验证（TASK-001/002/003/004 含自动化测试）

---

## 文档状态

| 属性 | 值 |
|------|-----|
| 版本 | v0.1 |
| 最后更新 | 2026-06-14 |
| 下一门禁 | G4 — 任务拆解完成 |
