#include "storage/StorageServiceImpl.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

using json = nlohmann::json;

namespace lp {

// ═══════════════════════════════════════════
// 构造
// ═══════════════════════════════════════════

StorageServiceImpl::StorageServiceImpl() {
    const std::string appDir = getAppDataDir_() + "\\LightPhrase";
    ensureDirectory_(appDir);
    filePath_ = appDir + "\\phrases.json";
    configPath_ = appDir + "\\config.json";
    spdlog::info("StorageService initialized, data path: {}", filePath_);
}

// ═══════════════════════════════════════════
// 路径
// ═══════════════════════════════════════════

std::string StorageServiceImpl::getFilePath() const {
    return filePath_;
}

bool StorageServiceImpl::setFilePath(const std::string& path) {
    if (path.empty()) {
        return false;
    }
    filePath_ = path;
    spdlog::info("StorageService data path changed to: {}", path);
    return true;
}

// ═══════════════════════════════════════════
// 加载
// ═══════════════════════════════════════════

StoreData StorageServiceImpl::load() {
    std::ifstream file(filePath_);
    if (!file.is_open()) {
        spdlog::info("Data file not found at {}, starting with empty data", filePath_);
        return StoreData{};
    }

    std::ostringstream oss;
    oss << file.rdbuf();
    file.close();

    const std::string content = oss.str();
    if (content.empty()) {
        return StoreData{};
    }

    try {
        return fromJson_(content);
    } catch (const std::exception& e) {
        spdlog::error("Failed to parse JSON: {}", e.what());
        backupCorrupted_(filePath_);
        return StoreData{};
    }
}

// ═══════════════════════════════════════════
// 保存
// ═══════════════════════════════════════════

bool StorageServiceImpl::save(const StoreData& data) {
    const std::string jsonText = toJson_(data);
    const std::string tmpPath = filePath_ + ".tmp";

    // 1. 写入临时文件
    {
        std::ofstream tmpFile(tmpPath, std::ios::trunc);
        if (!tmpFile.is_open()) {
            spdlog::error("Failed to open temp file for writing: {}", tmpPath);
            return false;
        }
        tmpFile << jsonText;
        tmpFile.close();
    }

    // 2. 验证临时文件
    {
        std::ifstream verifyFile(tmpPath);
        if (!verifyFile.is_open()) {
            spdlog::error("Failed to open temp file for verification: {}", tmpPath);
            return false;
        }
        std::ostringstream oss;
        oss << verifyFile.rdbuf();
        verifyFile.close();

        try {
            [[maybe_unused]] auto _ = json::parse(oss.str());
        } catch (const std::exception& e) {
            spdlog::error("Temp file validation failed: {}", e.what());
            std::remove(tmpPath.c_str());
            return false;
        }
    }

    // 3. 原子替换
    if (!MoveFileExA(tmpPath.c_str(), filePath_.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        spdlog::error("Failed to replace data file: {}", filePath_);
        std::remove(tmpPath.c_str());
        return false;
    }

    spdlog::info("Data saved successfully to {}", filePath_);
    return true;
}

// ═══════════════════════════════════════════
// JSON 序列化
// ═══════════════════════════════════════════

StoreData StorageServiceImpl::fromJson_(const std::string& jsonText) const {
    const json j = json::parse(jsonText);
    StoreData data;

    data.version_ = j.value("version", 1);

    if (j.contains("categories") && j["categories"].is_array()) {
        for (const auto& jCol : j["categories"]) {
            Column col;
            col.id_ = jCol.value("id", "");
            col.name_ = jCol.value("name", "");
            if (jCol.contains("phrases") && jCol["phrases"].is_array()) {
                for (const auto& jPh : jCol["phrases"]) {
                    Phrase ph;
                    ph.id_ = jPh.value("id", "");
                    ph.text_ = jPh.value("text", "");
                    col.phrases_.push_back(ph);
                }
            }
            data.categories_.push_back(col);
        }
    }

    if (j.contains("settings")) {
        const auto& s = j["settings"];
        data.settings_.hotkey_.modifiers_ = s.value("hotkey_modifiers", 3);
        data.settings_.hotkey_.key_ = s.value("hotkey_key", 220);
        data.settings_.hotkey_.enabled_ = s.value("hotkey_enabled", true);
    }

    return data;
}

std::string StorageServiceImpl::toJson_(const StoreData& data) const {
    json j;
    j["version"] = data.version_;

    json categoriesArr = json::array();
    for (const auto& col : data.categories_) {
        json jCol;
        jCol["id"] = col.id_;
        jCol["name"] = col.name_;

        json phrasesArr = json::array();
        for (const auto& ph : col.phrases_) {
            json jPh;
            jPh["id"] = ph.id_;
            jPh["text"] = ph.text_;
            phrasesArr.push_back(jPh);
        }
        jCol["phrases"] = phrasesArr;
        categoriesArr.push_back(jCol);
    }
    j["categories"] = categoriesArr;

    json settings;
    settings["hotkey_modifiers"] = data.settings_.hotkey_.modifiers_;
    settings["hotkey_key"] = data.settings_.hotkey_.key_;
    settings["hotkey_enabled"] = data.settings_.hotkey_.enabled_;
    j["settings"] = settings;

    return j.dump(2);
}

// ═══════════════════════════════════════════
// 辅助
// ═══════════════════════════════════════════

std::string StorageServiceImpl::getAppDataDir_() const {
#ifdef _WIN32
    char path[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, 0, path))) {
        return std::string(path);
    }
#endif
    return ".";
}

bool StorageServiceImpl::ensureDirectory_(const std::string& dir) const {
#ifdef _WIN32
    return CreateDirectoryA(dir.c_str(), nullptr) != 0 || GetLastError() == ERROR_ALREADY_EXISTS;
#else
    return true;
#endif
}

void StorageServiceImpl::backupCorrupted_(const std::string& filePath) const {
    const std::string bakPath = filePath + ".bak";
    if (MoveFileExA(filePath.c_str(), bakPath.c_str(),
                    MOVEFILE_REPLACE_EXISTING)) {
        spdlog::warn("Corrupted data file backed up to: {}", bakPath);
    } else {
        spdlog::error("Failed to backup corrupted file: {}", filePath);
    }
}

} // namespace lp
