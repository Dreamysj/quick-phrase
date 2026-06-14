#pragma once

#include <string>
#include "phrase/Models.h"

namespace lp {

/// 持久化存储服务接口（基础设施层）
class IStorageService {
public:
    virtual ~IStorageService() = default;

    /// 加载 JSON 数据文件
    /// 文件不存在或损坏时返回空 StoreData（不崩溃）
    virtual StoreData load() = 0;

    /// 原子写入 JSON 数据文件
    /// 策略：先写 .tmp → 验证 → 原子替换
    /// @return true 写入成功
    virtual bool save(const StoreData& data) = 0;

    /// 获取当前数据文件路径
    virtual std::string getFilePath() const = 0;

    /// 修改数据文件路径（P1 功能）
    /// @return true 设置成功
    virtual bool setFilePath(const std::string& path) = 0;
};

} // namespace lp
