#include "catch2/catch_amalgamated.hpp"
#include "engine/custom_stl/flat_hash_map.hpp"
#include <string>
#include <vector>

// origin: GameChanger-afk/flat-hash-map
// Origin has no license. File will be removed if autor would ask abuot it.
// Chancellorikseew chages:
// Tests rewriten with Catch2

TEST_CASE("FlatHashMap construction", "[FlatHashMap][ctor]") {
    SECTION("defult constructor") {
        FlatHashMap<int, std::string> map;
        REQUIRE(map.empty());
        REQUIRE(map.size() == 0);
    }
    SECTION("constructor with capacity") {
        FlatHashMap<int, std::string> map(100);
        REQUIRE(map.empty());
        REQUIRE(map.capacity() >= 100);
    }
    SECTION("constructor with iterators") {
        std::vector<std::pair<int, std::string>> vec = { { 1, "one" },{ 2, "two" },{ 3, "three" } };
        FlatHashMap<int, std::string> map(vec.begin(), vec.end());
        REQUIRE(map.size() == 3);
        REQUIRE(map[1] == "one");
        REQUIRE(map[2] == "two");
        REQUIRE(map[3] == "three");
    }
    SECTION("constructor initializer list") {
        FlatHashMap<int, std::string> map = { { 1, "one" },{ 2, "two" },{ 3, "three" } };
        REQUIRE(map.size() == 3);
        REQUIRE(map[1] == "one");
    }
    SECTION("copy constructor") {
        FlatHashMap<int, std::string> map1 = { { 1, "one" },{ 2, "two" } };
        FlatHashMap<int, std::string> map2(map1);
        REQUIRE(map2.size() == 2);
        REQUIRE(map2[1] == "one");
        REQUIRE(map2[2] == "two");
    }
    SECTION("move constructor") {
        FlatHashMap<int, std::string> map1 = { { 1, "one" },{ 2, "two" } };
        FlatHashMap<int, std::string> map2(std::move(map1));
        REQUIRE(map2.size() == 2);
        REQUIRE(map1.empty());
    }
    SECTION("copy assignment") {
        FlatHashMap<int, std::string> map1 = { { 1, "one" } };
        FlatHashMap<int, std::string> map2;
        map2 = map1;
        REQUIRE(map2.size() == 1);
        REQUIRE(map2[1] == "one");
    }
    SECTION("move assignment") {
        FlatHashMap<int, std::string> map1 = { { 1, "one" } };
        FlatHashMap<int, std::string> map2;
        map2 = std::move(map1);
        REQUIRE(map2.size() == 1);
        REQUIRE(map1.empty());
    }
    SECTION("initializer list assignment") {
        FlatHashMap<int, std::string> map;
        map = { { 1, "one" },{ 2, "two" } };
        REQUIRE(map.size() == 2);
        REQUIRE(map[1] == "one");
    }
    SECTION("swap") {
        FlatHashMap<int, std::string> map1 = { { 1, "one" } };
        FlatHashMap<int, std::string> map2 = { { 2, "two" } };
        map1.swap(map2);
        REQUIRE(map1.size() == 1);
        REQUIRE(map1[2] == "two");
        REQUIRE(map2.size() == 1);
        REQUIRE(map2[1] == "one");
    }
}

TEST_CASE("FlatHashMap add elements", "[FlatHashMap][add elements]") {
    SECTION("insert") {
        FlatHashMap<int, std::string> map;
        auto [it1, inserted1] = map.insert({ 1, "one" });
        REQUIRE(inserted1);
        REQUIRE(it1->first == 1);

        auto [it2, inserted2] = map.insert({ 1, "ONE" });
        REQUIRE(!inserted2);
        REQUIRE(map[1] == "one");
    }
    SECTION("emplace") {
        FlatHashMap<int, std::string> map;
        auto [it, inserted] = map.emplace(1, "one");
        REQUIRE(inserted);
        REQUIRE(map[1] == "one");
    }
}

TEST_CASE("FlatHashMap remove elements", "[FlatHashMap][remove elements]") {
    SECTION("erase by key") {
        FlatHashMap<int, std::string> map = { { 1, "one" },{ 2, "two" } };
        REQUIRE(map.erase(1) == 1);
        REQUIRE(map.size() == 1);
        REQUIRE(!map.contains(1));
        REQUIRE(map.erase(1) == 0);
    }
    SECTION("erase by iterator") {
        FlatHashMap<int, std::string> map = { { 1, "one" },{ 2, "two" } };
        auto it = map.find(1);
        map.erase(it);
        REQUIRE(map.size() == 1);
        REQUIRE(!map.contains(1));
    }
    SECTION("clear") {
        FlatHashMap<int, std::string> map = { { 1, "one" },{ 2, "two" } };
        map.clear();
        REQUIRE(map.empty());
        REQUIRE(map.size() == 0);
    }
}

TEST_CASE("FlatHashMap accessors", "[FlatHashMap][accessors]") {
    SECTION("operator bracket") {
        FlatHashMap<int, std::string> map;
        map[1] = "one";
        REQUIRE(map[1] == "one");
        map[1] = "ONE";
        REQUIRE(map[1] == "ONE");
    }
    SECTION("at") {
        FlatHashMap<int, std::string> map = { { 1, "one" } };
        REQUIRE(map.at(1) == "one");

        bool exception_thrown = false;
        try {
            map.at(2);
        }
        catch (const std::out_of_range&) {
            exception_thrown = true;
        }
        REQUIRE(exception_thrown);
    }
    SECTION("find") {
        FlatHashMap<int, std::string> map = { { 1, "one" },{ 2, "two" } };
        auto it = map.find(1);
        REQUIRE(it != map.end());
        REQUIRE(it->second == "one");

        auto it2 = map.find(3);
        REQUIRE(it2 == map.end());
    }
    SECTION("contains") {
        FlatHashMap<int, std::string> map = { { 1, "one" } };
        REQUIRE(map.contains(1));
        REQUIRE(!map.contains(2));
    }
    SECTION("count") {
        FlatHashMap<int, std::string> map = { { 1, "one" } };
        REQUIRE(map.count(1) == 1);
        REQUIRE(map.count(2) == 0);
    }
    SECTION("non const iterators") {
        FlatHashMap<int, std::string> map = { { 1, "one" },{ 2, "two" },{ 3, "three" } };
        int count = 0;
        for (auto it = map.begin(); it != map.end(); ++it) {
            ++count;
        }
        REQUIRE(count == 3);
        count = 0;
        for (const auto& [key, value] : map) {
            ++count;
        }
        REQUIRE(count == 3);
    }
    SECTION("const iterators") {
        const FlatHashMap<int, std::string> map = { { 1, "one" },{ 2, "two" } };
        int count = 0;
        for (auto it = map.cbegin(); it != map.cend(); ++it) {
            ++count;
        }
        REQUIRE(count == 2);
    }
}

TEST_CASE("FlatHashMap reserve", "[FlatHashMap][reserve]") {
    FlatHashMap<int, std::string> map;
    map.reserve(100);
    REQUIRE(map.capacity() >= 100);
}

TEST_CASE("FlatHashMap load factor", "[FlatHashMap][load factor]") {
    SECTION("load factor") {
        FlatHashMap<int, std::string> map;
        map.insert({ 1, "one" });
        REQUIRE(map.load_factor() > 0.0f);
    }
    SECTION("max load factor") {
        FlatHashMap<int, std::string> map;
        map.max_load_factor(0.5f);
        REQUIRE(map.max_load_factor() == 0.5f);
    }
}

TEST_CASE("FlatHashMap large insertion", "[FlatHashMap][large insertion]") {
    FlatHashMap<int, int> map;
    const int N = 10000;
    for (int i = 0; i < N; ++i) {
        map[i] = i * 2;
    }
    REQUIRE(map.size() == N);
    for (int i = 0; i < N; ++i) {
        REQUIRE(map[i] == i * 2);
    }
}

TEST_CASE("FlatHashMap collision handling", "[FlatHashMap][collision handling]") {
    struct BadHash {
        size_t operator()(int key) const { return key % 4; }
    };

    FlatHashMap<int, std::string, BadHash> map;
    for (int i = 0; i < 20; ++i) {
        map[i] = "value" + std::to_string(i);
    }

    REQUIRE(map.size() == 20);
    for (int i = 0; i < 20; ++i) {
        REQUIRE(map[i] == "value" + std::to_string(i));
    }
}
