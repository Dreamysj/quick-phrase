#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace lp {

// ── 常用语条目 ──
struct Phrase {
    std::string id_;       // 唯一标识，如 "p_001"
    std::string text_;     // 常用语完整文本
};

// ── 分类（列） ──
struct Column {
    std::string id_;              // 唯一标识，如 "c_001"
    std::string name_;            // 分类名称
    std::vector<Phrase> phrases_; // 该分类下的常用语列表
};

// ── 设置中的热键配置 ──
struct HotkeyConfig {
    int modifiers_ = 3;    // MOD_ALT | MOD_CONTROL (wxACCEL_ALT | wxACCEL_CTRL)
    int key_ = 220;        // VK_OEM_5 = '\' 键
    bool enabled_ = true;
};

// ── 设置 ──
struct Settings {
    HotkeyConfig hotkey_;
};

// ── 持久化的完整数据 ──
struct StoreData {
    int version_ = 1;
    std::vector<Column> categories_;
    Settings settings_;
};

} // namespace lp
