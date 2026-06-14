#include <catch2/catch_test_macros.hpp>

#include "phrase/PhraseStoreImpl.h"

using namespace lp;

// 辅助：创建含 3 个默认分类的 StoreData
StoreData makeDefaultData() {
    StoreData data;
    for (int i = 1; i <= 3; ++i) {
        Column col;
        col.id_ = "c_00" + std::to_string(i);
        col.name_ = "分类" + std::to_string(i);
        data.categories_.push_back(col);
    }
    return data;
}

TEST_CASE("PhraseStoreImpl: 新增分类", "[phrase][column]") {
    PhraseStoreImpl store;
    store.importData(makeDefaultData());

    SECTION("正常新增") {
        Column col = store.addColumn("新分类");
        REQUIRE(!col.id_.empty());
        REQUIRE(col.name_ == "新分类");
        REQUIRE(store.getColumns().size() == 4);
    }

    SECTION("空名称拒接") {
        Column col = store.addColumn("");
        REQUIRE(col.id_.empty());
        REQUIRE(store.getColumns().size() == 3);
    }

    SECTION("达到上限 10 个后拒绝") {
        for (int i = 0; i < 7; ++i) {
            store.addColumn("col" + std::to_string(i));
        }
        REQUIRE(store.getColumns().size() == 10);
        Column col = store.addColumn("第11个");
        REQUIRE(col.id_.empty());
        REQUIRE(store.getColumns().size() == 10);
    }
}

TEST_CASE("PhraseStoreImpl: 重命名分类", "[phrase][column]") {
    PhraseStoreImpl store;
    store.importData(makeDefaultData());

    SECTION("正常重命名") {
        bool ok = store.renameColumn("c_001", "问候语");
        REQUIRE(ok);
        REQUIRE(store.getColumns()[0].name_ == "问候语");
    }

    SECTION("空名称拒绝") {
        bool ok = store.renameColumn("c_001", "");
        REQUIRE(!ok);
        REQUIRE(store.getColumns()[0].name_ == "分类1");
    }

    SECTION("不存在的分类") {
        bool ok = store.renameColumn("c_999", "不存在");
        REQUIRE(!ok);
    }
}

TEST_CASE("PhraseStoreImpl: 删除分类", "[phrase][column]") {
    PhraseStoreImpl store;
    store.importData(makeDefaultData());

    SECTION("正常删除（≥4 个时）") {
        store.addColumn("临时");
        REQUIRE(store.getColumns().size() == 4);
        bool ok = store.deleteColumn("c_003");
        REQUIRE(ok);
        REQUIRE(store.getColumns().size() == 3);
    }

    SECTION("达到下限 3 个时拒绝") {
        bool ok = store.deleteColumn("c_001");
        REQUIRE(!ok);
        REQUIRE(store.getColumns().size() == 3);
    }

    SECTION("不存在的分类删除返回 false") {
        bool ok = store.deleteColumn("c_999");
        REQUIRE(!ok);
    }
}

TEST_CASE("PhraseStoreImpl: 新增常用语", "[phrase][phrase]") {
    PhraseStoreImpl store;
    store.importData(makeDefaultData());

    SECTION("正常新增") {
        Phrase p = store.addPhrase("c_001", "你好，感谢您的来信。");
        REQUIRE(!p.id_.empty());
        REQUIRE(p.text_ == "你好，感谢您的来信。");
        REQUIRE(store.getPhrases("c_001").size() == 1);
    }

    SECTION("空文本拒绝") {
        Phrase p = store.addPhrase("c_001", "");
        REQUIRE(p.id_.empty());
        REQUIRE(store.getPhrases("c_001").empty());
    }

    SECTION("不存在的分类返回空") {
        Phrase p = store.addPhrase("c_999", "测试");
        REQUIRE(p.id_.empty());
    }

    SECTION("达到 200 条上限后拒绝") {
        for (int i = 0; i < 200; ++i) {
            Phrase p = store.addPhrase("c_001", "短语" + std::to_string(i));
            REQUIRE(!p.id_.empty());
        }
        Phrase overflow = store.addPhrase("c_001", "第201条");
        REQUIRE(overflow.id_.empty());
        REQUIRE(store.getPhrases("c_001").size() == 200);
    }
}

TEST_CASE("PhraseStoreImpl: 编辑常用语", "[phrase][phrase]") {
    PhraseStoreImpl store;
    store.importData(makeDefaultData());
    Phrase p = store.addPhrase("c_001", "原文");

    SECTION("正常编辑") {
        bool ok = store.updatePhrase(p.id_, "修改后文本");
        REQUIRE(ok);
        REQUIRE(store.getPhrases("c_001")[0].text_ == "修改后文本");
    }

    SECTION("空文本拒绝") {
        bool ok = store.updatePhrase(p.id_, "");
        REQUIRE(!ok);
        REQUIRE(store.getPhrases("c_001")[0].text_ == "原文");
    }

    SECTION("不存在的短语") {
        bool ok = store.updatePhrase("p_999", "不存在");
        REQUIRE(!ok);
    }
}

TEST_CASE("PhraseStoreImpl: 删除常用语", "[phrase][phrase]") {
    PhraseStoreImpl store;
    store.importData(makeDefaultData());
    store.addPhrase("c_001", "短语A");
    Phrase p2 = store.addPhrase("c_001", "短语B");

    store.deletePhrase(p2.id_);
    REQUIRE(store.getPhrases("c_001").size() == 1);
    REQUIRE(store.getPhrases("c_001")[0].text_ == "短语A");

    // 删除不存在的短语不崩溃
    store.deletePhrase("p_999");
    REQUIRE(store.getPhrases("c_001").size() == 1);
}

TEST_CASE("PhraseStoreImpl: 分类内搜索", "[phrase][search]") {
    PhraseStoreImpl store;
    store.importData(makeDefaultData());
    store.addPhrase("c_001", "你好，感谢您的来信。");
    store.addPhrase("c_001", "您好，请问有什么可以帮您？");
    store.addPhrase("c_001", "请稍等，我查询一下。");

    SECTION("匹配搜索") {
        auto results = store.searchInColumn("c_001", "感谢");
        REQUIRE(results.size() == 1);
        REQUIRE(results[0].text_.find("感谢") != std::string::npos);
    }

    SECTION("无匹配") {
        auto results = store.searchInColumn("c_001", "不存在");
        REQUIRE(results.empty());
    }

    SECTION("空关键词返回全部") {
        auto results = store.searchInColumn("c_001", "");
        REQUIRE(results.size() == 3);
    }

    SECTION("不存在的分类返回空") {
        auto results = store.searchInColumn("c_999", "test");
        REQUIRE(results.empty());
    }
}

TEST_CASE("PhraseStoreImpl: 数据导入导出", "[phrase][persist]") {
    PhraseStoreImpl store;
    store.importData(makeDefaultData());
    store.addPhrase("c_001", "测试文本");
    store.addColumn("新分类");

    // 导出再导入到新实例
    StoreData exported = store.exportData();
    PhraseStoreImpl store2;
    store2.importData(exported);

    REQUIRE(store2.getColumns().size() == 4);
    REQUIRE(store2.getColumns()[0].name_ == "分类1");
    REQUIRE(store2.getColumns()[3].name_ == "新分类");
    REQUIRE(store2.getPhrases("c_001").size() == 1);
    REQUIRE(store2.getPhrases("c_001")[0].text_ == "测试文本");
}

TEST_CASE("PhraseStoreImpl: 计数器恢复", "[phrase][persist]") {
    PhraseStoreImpl store;
    store.importData(makeDefaultData());

    // 新增一条短语后导出
    Phrase p1 = store.addPhrase("c_001", "第一条");
    StoreData data = store.exportData();

    // 新实例导入后继续新增
    PhraseStoreImpl store2;
    store2.importData(data);
    Phrase p2 = store2.addPhrase("c_001", "第二条");

    // 新 ID 不应冲突
    REQUIRE(p2.id_ != p1.id_);
    REQUIRE(store2.getPhrases("c_001").size() == 2);
}
