#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "phrase/IPhraseStore.h"
#include "phrase/Models.h"

namespace lp {

/// IPhraseStore 的具体实现
/// 纯内存存储，所有数据通过 importData/exportData 与持久层交互
class PhraseStoreImpl : public IPhraseStore {
public:
    PhraseStoreImpl() = default;

    // ── 分类管理 ──
    std::vector<Column> getColumns() const override;
    Column addColumn(const std::string& name) override;
    bool renameColumn(const std::string& id, const std::string& newName) override;
    bool deleteColumn(const std::string& id) override;

    // ── 常用语管理 ──
    std::vector<Phrase> getPhrases(const std::string& columnId) const override;
    Phrase addPhrase(const std::string& columnId, const std::string& text) override;
    bool updatePhrase(const std::string& phraseId, const std::string& newText) override;
    void deletePhrase(const std::string& phraseId) override;

    // ── 搜索 ──
    std::vector<Phrase> searchInColumn(
        const std::string& columnId,
        const std::string& keyword) const override;

    // ── 数据导入导出 ──
    StoreData exportData() const override;
    void importData(const StoreData& data) override;

    // ── 常量 ──
    static constexpr std::size_t kMinColumns = 3;
    static constexpr std::size_t kMaxColumns = 10;
    static constexpr std::size_t kMaxPhrasesPerColumn = 200;

    // settings 访问（P0 持久化）
    const Settings& settings() const { return settings_; }
    void setSettings(const Settings& s) { settings_ = s; }

private:
    // 查找分类的辅助方法
    Column* findColumn_(const std::string& id);
    const Column* findColumn_(const std::string& id) const;

    // 查找常用语的辅助方法
    Phrase* findPhrase_(const std::string& id);
    const Phrase* findPhrase_(const std::string& id) const;

    // 生成新 ID
    std::string generateColumnId_() const;
    std::string generatePhraseId_() const;

    std::vector<Column> columns_;
    Settings settings_;
    int columnCounter_ = 0;
    int phraseCounter_ = 0;
};

} // namespace lp
