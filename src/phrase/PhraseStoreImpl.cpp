#include "phrase/PhraseStoreImpl.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace lp {

// ═══════════════════════════════════════════
// 辅助：查找
// ═══════════════════════════════════════════

Column* PhraseStoreImpl::findColumn_(const std::string& id) {
    const auto it = std::find_if(columns_.begin(), columns_.end(),
        [&id](const Column& c) { return c.id_ == id; });
    return (it != columns_.end()) ? &(*it) : nullptr;
}

const Column* PhraseStoreImpl::findColumn_(const std::string& id) const {
    const auto it = std::find_if(columns_.begin(), columns_.end(),
        [&id](const Column& c) { return c.id_ == id; });
    return (it != columns_.end()) ? &(*it) : nullptr;
}

Phrase* PhraseStoreImpl::findPhrase_(const std::string& id) {
    for (auto& col : columns_) {
        auto it = std::find_if(col.phrases_.begin(), col.phrases_.end(),
            [&id](const Phrase& p) { return p.id_ == id; });
        if (it != col.phrases_.end()) {
            return &(*it);
        }
    }
    return nullptr;
}

const Phrase* PhraseStoreImpl::findPhrase_(const std::string& id) const {
    for (const auto& col : columns_) {
        auto it = std::find_if(col.phrases_.begin(), col.phrases_.end(),
            [&id](const Phrase& p) { return p.id_ == id; });
        if (it != col.phrases_.end()) {
            return &(*it);
        }
    }
    return nullptr;
}

// ═══════════════════════════════════════════
// 辅助：ID 生成
// ═══════════════════════════════════════════

std::string PhraseStoreImpl::generateColumnId_() const {
    std::ostringstream oss;
    oss << "c_" << std::setfill('0') << std::setw(3) << (columnCounter_ + 1);
    return oss.str();
}

std::string PhraseStoreImpl::generatePhraseId_() const {
    std::ostringstream oss;
    oss << "p_" << std::setfill('0') << std::setw(3) << (phraseCounter_ + 1);
    return oss.str();
}

// ═══════════════════════════════════════════
// 分类管理
// ═══════════════════════════════════════════

std::vector<Column> PhraseStoreImpl::getColumns() const {
    return columns_;
}

Column PhraseStoreImpl::addColumn(const std::string& name) {
    if (name.empty()) {
        return Column{};
    }
    if (columns_.size() >= kMaxColumns) {
        return Column{};
    }
    ++columnCounter_;
    Column col;
    col.id_ = generateColumnId_();
    col.name_ = name;
    columns_.push_back(col);
    return col;
}

bool PhraseStoreImpl::renameColumn(const std::string& id,
                                    const std::string& newName) {
    if (newName.empty()) {
        return false;
    }
    auto* col = findColumn_(id);
    if (!col) {
        return false;
    }
    col->name_ = newName;
    return true;
}

bool PhraseStoreImpl::deleteColumn(const std::string& id) {
    if (columns_.size() <= kMinColumns) {
        return false;
    }
    const auto it = std::find_if(columns_.begin(), columns_.end(),
        [&id](const Column& c) { return c.id_ == id; });
    if (it == columns_.end()) {
        return false;
    }
    columns_.erase(it);
    return true;
}

// ═══════════════════════════════════════════
// 常用语管理
// ═══════════════════════════════════════════

std::vector<Phrase> PhraseStoreImpl::getPhrases(
    const std::string& columnId) const {
    const auto* col = findColumn_(columnId);
    if (!col) {
        return {};
    }
    return col->phrases_;
}

Phrase PhraseStoreImpl::addPhrase(const std::string& columnId,
                                   const std::string& text) {
    if (text.empty()) {
        return Phrase{};
    }
    auto* col = findColumn_(columnId);
    if (!col) {
        return Phrase{};
    }
    if (col->phrases_.size() >= kMaxPhrasesPerColumn) {
        return Phrase{};
    }
    ++phraseCounter_;
    Phrase p;
    p.id_ = generatePhraseId_();
    p.text_ = text;
    col->phrases_.push_back(p);
    return p;
}

bool PhraseStoreImpl::updatePhrase(const std::string& phraseId,
                                    const std::string& newText) {
    if (newText.empty()) {
        return false;
    }
    auto* p = findPhrase_(phraseId);
    if (!p) {
        return false;
    }
    p->text_ = newText;
    return true;
}

void PhraseStoreImpl::deletePhrase(const std::string& phraseId) {
    for (auto& col : columns_) {
        const auto it = std::find_if(col.phrases_.begin(), col.phrases_.end(),
            [&phraseId](const Phrase& p) { return p.id_ == phraseId; });
        if (it != col.phrases_.end()) {
            col.phrases_.erase(it);
            return;
        }
    }
}

// ═══════════════════════════════════════════
// 搜索
// ═══════════════════════════════════════════

std::vector<Phrase> PhraseStoreImpl::searchInColumn(
    const std::string& columnId,
    const std::string& keyword) const {
    const auto* col = findColumn_(columnId);
    if (!col) {
        return {};
    }
    if (keyword.empty()) {
        return col->phrases_;
    }
    std::vector<Phrase> results;
    for (const auto& p : col->phrases_) {
        if (p.text_.find(keyword) != std::string::npos) {
            results.push_back(p);
        }
    }
    return results;
}

// ═══════════════════════════════════════════
// 数据导入导出
// ═══════════════════════════════════════════

StoreData PhraseStoreImpl::exportData() const {
    StoreData data;
    data.categories_ = columns_;
    data.settings_ = settings_;
    return data;
}

void PhraseStoreImpl::importData(const StoreData& data) {
    columns_ = data.categories_;
    settings_ = data.settings_;

    // 从已有数据恢复计数器
    columnCounter_ = 0;
    phraseCounter_ = 0;
    for (const auto& col : columns_) {
        // 解析分类计数器
        if (col.id_.size() > 2 && col.id_[0] == 'c' && col.id_[1] == '_') {
            const int num = std::stoi(col.id_.substr(2));
            if (num > columnCounter_) {
                columnCounter_ = num;
            }
        }
        for (const auto& p : col.phrases_) {
            if (p.id_.size() > 2 && p.id_[0] == 'p' && p.id_[1] == '_') {
                const int num = std::stoi(p.id_.substr(2));
                if (num > phraseCounter_) {
                    phraseCounter_ = num;
                }
            }
        }
    }
}

} // namespace lp
