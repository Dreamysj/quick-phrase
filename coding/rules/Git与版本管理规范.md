# Git 与版本管理规范

## 核心原则

> AI 编码时的 Git 操作往往过于随意——要么从不提交（一次性堆几千行），要么提交信息毫无意义（"fix" "update"）。本规范强制 AI 建立**细粒度、可回溯、可回退**的提交习惯。

---

## 提交粒度

### 最小提交单元

**一个提交 = 一个可独立验证的功能增量**

| 适合提交 | 不适合提交 |
|---------|-----------|
| "完成 IPhraseStore 接口定义" | "改了 15 个文件" |
| "实现 JsonPhraseStore::addPhrase" | "修复若干问题" |
| "对接 MainWindow 和 PhrasePopup 信号槽" | "今天的进度" |
| "CMakeLists.txt 配置 vcpkg 依赖" | "init" |

### 提交频率

| 情况 | 频率 |
|------|------|
| 正常编码 | 每完成一个 DoD 增量（约每 50~200 行）提交一次 |
| 探索性编码（不确定方案是否可行） | 在试验性分支上，每完成一个试验点提交一次 |
| Bug 修复 | 每修复一个 bug 提交一次（修复 + 验证一起提交） |
| 重构 | 每完成一个重构步骤提交一次（见下方"重构提交策略"） |

---

## 提交信息格式

### 格式规范

```
<type>(<scope>): <subject>

[body]
```

| 字段 | 说明 | 示例 |
|------|------|------|
| type | 变更类型 | feat, fix, refactor, test, chore, docs |
| scope | 影响的模块/层（可选） | ui, domain, infra, app |
| subject | 一句话描述（≤ 50 字符，中文） | "实现 PhrasePopup 的悬浮预览功能" |
| body | 详细说明（可选，每行 ≤ 72 字符） | 列出关键改动和原因 |

### Type 速查

| Type | 使用场景 |
|------|---------|
| `feat` | 新增功能点（对应一个 TASK 步骤） |
| `fix` | 修复 bug |
| `refactor` | 重构：改结构不改行为 |
| `test` | 添加或修改测试 |
| `chore` | 构建配置、依赖更新、脚本 |
| `docs` | 文档更新（注释、README、DoD 记录） |

### 示例

```
feat(domain): 实现 IPhraseStore 接口和 JsonPhraseStore

- 定义 Column、Phrase 数据结构
- 实现 JSON 文件读写
- 支持最多 10 列、每列 200 条常用语
- DoD: 增删改查通过，重启数据保留
```

```
fix(ui): 修复 PhrasePopup 在多显示器下的位置偏移

弹出位置在副屏时计算错误，原因是使用了主屏坐标。
改为使用当前光标所在屏幕的坐标。
```

```
refactor(domain): 将常用语检索从线性查找改为哈希表

原因：200 条常用语线性查找耗时 15ms，改用哈希表降至 < 1ms。
关联 ADR-003。
```

---

## 回退与分支策略

### 日常开发分支

```
main
  └─ dev/{{PROJECT_NAME}}           # 开发主分支
       ├─ feat/task-001-cmake        # 每个 TASK 一个分支（可选）
       ├─ feat/task-002-tray
       └─ feat/task-003-data
```

### 回退操作指南

| 场景 | 操作 | 命令 |
|------|------|------|
| 上一次提交搞砸了，想重来 | 软回退（保留改动） | `git reset --soft HEAD~1` |
| 上一次提交完全错了，改动也不要 | 硬回退 | `git reset --hard HEAD~1` |
| 需要回退到更早的状态 | 先 stash 当前改动，再 reset | `git stash` + `git reset --hard <commit>` |
| 不确定是否要保留当前改动 | 开新分支保存，再回退 | `git checkout -b backup/xxx` + `git checkout main; git reset --hard` |

### AI 在回退前必须做的事

1. **先 commit 或 stash 当前状态**——即使你觉得它是错的
2. 在 commit message 中写明"这是回退前的快照"
3. 回退完成后验证编译通过
4. 如果目的是重构（保留功能、改结构），确认 `refactor` type

---

## 重构提交策略

重构最容易出问题——改了大量代码后才发现思路错了。按以下步骤拆分重构提交：

```
重构步骤（每个步骤一次提交）:

1. refactor: 提取接口（如从具体类提取 Ixxx 纯虚接口）
   └─ 此时旧代码仍可编译运行

2. refactor: 创建新实现类（继承接口，迁移逻辑）
   └─ 新旧并存，可对比行为

3. refactor: 切换调用方到新接口
   └─ 逐个调用方迁移，每次迁移后验证

4. chore: 删除旧代码
   └─ 确认所有调用方已迁移后，删除旧实现
```

**约束**：禁止在一步内完成"删除旧代码 + 写新代码"——如果新代码有问题，旧代码已经没了，回退成本极高。

---

## .gitignore 模板

```gitignore
# 构建产物
build/
cmake-build-*/
out/

# IDE
.idea/
.vscode/
*.user
*.suo

# 依赖
vcpkg_installed/
packages/

# 运行时产物
*.log
*.tmp

# 操作系统
.DS_Store
Thumbs.db
```

---

## 自检清单

| # | Check | Standard |
|---|-------|----------|
| 1 | 提交粒度 | 每个提交对应一个可验证的功能增量 |
| 2 | 提交信息格式 | `<type>(<scope>): <subject>` 格式正确 |
| 3 | 无大杂烩提交 | 单个提交不跨模块、不混 type |
| 4 | 破坏性改动前有快照 | 重构前最后一条 commit 是可回退的 |
| 5 | .gitignore 已配置 | 构建产物和 IDE 文件不在版本控制中 |

## 约束
1. 禁止 `git add .` 后 `git commit -m "update"`——这是最差的提交习惯
2. 禁止在未提交的情况下进行破坏性改动（删除大量代码、更换实现方案）
3. 每个 TASK 完成时，应有一条对应的 `feat` 提交
