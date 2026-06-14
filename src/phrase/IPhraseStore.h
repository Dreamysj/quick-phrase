#pragma once

#include <string>
#include <vector>
#include "phrase/Models.h"

namespace lp {

/// 常用语数据存储接口（领域层核心）
class IPhraseStore {
public:
    virtual ~IPhraseStore() = default;

    // ── 分类管理 ──

    /// 获取全部分类
    virtual std::vector<Column> getColumns() const = 0;

    /// 新增分类
    /// @param name 分类名称
    /// @return 新分类对象；名称为空或超过上限（10）时返回空 Column
    virtual Column addColumn(const std::string& name) = 0;

    /// 重命名分类
    /// @return true 成功
    virtual bool renameColumn(const std::string& id, const std::string& newName) = 0;

    /// 删除分类（含其中全部常用语）
    /// @return true 成功；分类数低于下限（3）时失败
    virtual bool deleteColumn(const std::string& id) = 0;

    // ── 常用语管理 ──

    /// 获取某分类下全部常用语
    virtual std::vector<Phrase> getPhrases(const std::string& columnId) const = 0;

    /// 新增常用语到指定分类
    /// @return 新 Phrase；文本为空或超过上限（200）时返回空 Phrase
    virtual Phrase addPhrase(const std::string& columnId, const std::string& text) = 0;

    /// 编辑常用语文本
    /// @return true 成功
    virtual bool updatePhrase(const std::string& phraseId, const std::string& newText) = 0;

    /// 删除常用语
    virtual void deletePhrase(const std::string& phraseId) = 0;

    // ── 搜索 ──

    /// 在当前分类内搜索常用语（简单子串匹配）
    /// @param columnId 分类 ID
    /// @param keyword 搜索关键词；空字符串返回全部
    /// @return 匹配的常用语列表
    virtual std::vector<Phrase> searchInColumn(
        const std::string& columnId,
        const std::string& keyword) const = 0;

    // ── 数据导入导出 ──

    /// 导出全部数据（供持久化使用）
    virtual StoreData exportData() const = 0;

    /// 从外部数据导入（替换当前全部数据）
    virtual void importData(const StoreData& data) = 0;
};

} // namespace lp
