#pragma once

#include <string>

#include "storage/IStorageService.h"
#include "phrase/Models.h"

namespace lp {

/// JSON 文件持久化实现
/// 数据文件默认路径: %APPDATA%/LightPhrase/phrases.json
/// 配置固定存储:     %APPDATA%/LightPhrase/config.json (< 1KB)
class StorageServiceImpl : public IStorageService {
public:
    StorageServiceImpl();

    StoreData load() override;
    bool save(const StoreData& data) override;
    std::string getFilePath() const override;
    bool setFilePath(const std::string& path) override;

private:
    /// 获取 AppData 目录（%APPDATA%）
    std::string getAppDataDir_() const;

    /// 确保目录存在
    bool ensureDirectory_(const std::string& dir) const;

    /// 从 nlohmann::json 反序列化为 StoreData
    StoreData fromJson_(const std::string& jsonText) const;

    /// 将 StoreData 序列化为 nlohmann::json 字符串
    std::string toJson_(const StoreData& data) const;

    /// 备份损坏文件（重命名为 .bak）
    void backupCorrupted_(const std::string& filePath) const;

    std::string filePath_;
    std::string configPath_;
};

} // namespace lp
