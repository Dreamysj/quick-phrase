#include <catch2/catch_test_macros.hpp>

#include <cstdio>
#include <fstream>

#include "storage/StorageServiceImpl.h"

using namespace lp;

// 辅助：创建含示例数据的 StoreData
StoreData makeStoreData() {
    StoreData data;
    data.version_ = 1;
    // 类别 1
    Column col1;
    col1.id_ = "c_001";
    col1.name_ = "问候语";
    Phrase p1{"p_001", "你好，感谢您的来信。"};
    Phrase p2{"p_002", "您好，请问有什么可以帮您？"};
    col1.phrases_ = {p1, p2};
    data.categories_.push_back(col1);
    // 类别 2
    Column col2;
    col2.id_ = "c_002";
    col2.name_ = "技术支持";
    data.categories_.push_back(col2);
    // 类别 3
    Column col3;
    col3.id_ = "c_003";
    col3.name_ = "代码片段";
    data.categories_.push_back(col3);
    return data;
}

TEST_CASE("StorageServiceImpl: 保存并重新加载", "[storage][roundtrip]") {
    StorageServiceImpl storage;
    const StoreData original = makeStoreData();

    // 保存
    REQUIRE(storage.save(original));

    // 重新加载
    StoreData loaded = storage.load();
    REQUIRE(loaded.version_ == 1);
    REQUIRE(loaded.categories_.size() == 3);
    REQUIRE(loaded.categories_[0].name_ == "问候语");
    REQUIRE(loaded.categories_[0].phrases_.size() == 2);
    REQUIRE(loaded.categories_[0].phrases_[0].text_ == "你好，感谢您的来信。");
}

TEST_CASE("StorageServiceImpl: 加载不存在的文件返回空数据", "[storage]") {
    StorageServiceImpl storage;
    // 切换到一个确定不存在的路径
    storage.setFilePath("C:\\Temp\\nonexistent_dir\\phrases.json");
    StoreData data = storage.load();
    REQUIRE(data.categories_.empty());
}

TEST_CASE("StorageServiceImpl: 保存空数据", "[storage]") {
    StorageServiceImpl storage;
    StoreData empty;
    REQUIRE(storage.save(empty));

    StoreData loaded = storage.load();
    REQUIRE(loaded.categories_.empty());
}

TEST_CASE("StorageServiceImpl: setFilePath 修改路径", "[storage]") {
    StorageServiceImpl storage;
    const std::string original = storage.getFilePath();
    REQUIRE(!original.empty());

    REQUIRE(storage.setFilePath("C:\\Temp\\test_phrases.json"));
    REQUIRE(storage.getFilePath() == "C:\\Temp\\test_phrases.json");
}

TEST_CASE("StorageServiceImpl: setFilePath 空路径拒绝", "[storage]") {
    StorageServiceImpl storage;
    REQUIRE(!storage.setFilePath(""));
}

TEST_CASE("StorageServiceImpl: 特殊字符文本", "[storage]") {
    StorageServiceImpl storage;
    StoreData data = makeStoreData();
    // 添加含特殊字符的常用语
    Phrase special{"p_special", "★ Hello 世界 ™ € 😊\n第二行\t制表符"};
    data.categories_[0].phrases_.push_back(special);

    REQUIRE(storage.save(data));

    StoreData loaded = storage.load();
    REQUIRE(loaded.categories_[0].phrases_.size() == 3);
    REQUIRE(loaded.categories_[0].phrases_[2].id_ == "p_special");
    // 文本应完整保留
    REQUIRE(loaded.categories_[0].phrases_[2].text_.find("★") != std::string::npos);
    REQUIRE(loaded.categories_[0].phrases_[2].text_.find("😊") != std::string::npos);
    REQUIRE(loaded.categories_[0].phrases_[2].text_.find("\n") != std::string::npos);
}

TEST_CASE("StorageServiceImpl: 热键设置持久化", "[storage]") {
    StorageServiceImpl storage;
    StoreData data = makeStoreData();
    data.settings_.hotkey_.modifiers_ = 5; // ALT + SHIFT
    data.settings_.hotkey_.key_ = 0x46;     // 'F' 键
    data.settings_.hotkey_.enabled_ = false;

    REQUIRE(storage.save(data));

    StoreData loaded = storage.load();
    REQUIRE(loaded.settings_.hotkey_.modifiers_ == 5);
    REQUIRE(loaded.settings_.hotkey_.key_ == 0x46);
    REQUIRE(loaded.settings_.hotkey_.enabled_ == false);
}
