#include "Indexes.hpp"

#include <gtest/gtest.h>
#include <initializer_list>
#include <string>
#include <type_traits>

static_assert(std::is_abstract_v<IDictionary<int, int>>);
static_assert(std::is_abstract_v<DictionaryBase<int, int>>);
static_assert(std::is_base_of_v<IDictionary<int, int>, DictionaryBase<int, int>>);
static_assert(std::is_base_of_v<DictionaryBase<int, int>, AVLTree<int, int>>);
static_assert(std::is_base_of_v<DictionaryBase<int, int>, SortedDictionary<int, int>>);

struct Edition {
    int year;
};

struct Book {
    std::string author;
    Edition edition;
};

struct NewestFirst {
    bool operator()(const Edition& left, const Edition& right) const {
        return left.year > right.year;
    }
};

static DynamicArray<Book> SampleBooks() {
    DynamicArray<Book> books;
    books.PushBack({"Lem", {1961}});
    books.PushBack({"Asimov", {1951}});
    books.PushBack({"Lem", {1959}});
    books.PushBack({"Clarke", {1968}});
    books.PushBack({"Herbert", {1961}});
    return books;
}

static DynamicArray<int> Positions(std::initializer_list<int> values) {
    DynamicArray<int> result;
    for (int position : values) {
        result.PushBack(position);
    }
    return result;
}

TEST(Indexes, ExtractsStringKeysFromBooks) {
    const auto books = SampleBooks();
    using Group = DynamicArray<int>;
    const Index<std::string> avl(books, &Book::author, std::make_unique<AVLTree<std::string, Group>>());
    const Index<std::string> sorted(books, &Book::author, std::make_unique<SortedDictionary<std::string, Group>>());
    const Index<std::string>* indexes[] = {&avl, &sorted};

    for (const auto* index : indexes) {
        EXPECT_EQ(index->GetCount(), 4);
        EXPECT_EQ(index->Get("Lem"), Positions({0, 2}));
        EXPECT_FALSE(index->ContainsKey("Tolkien"));
        EXPECT_EQ(index->FindRange("Asimov", "Lem"), Positions({1, 3, 4}));
    }
}

TEST(Indexes, UsesCustomOrderForLookupAndRange) {
    const auto books = SampleBooks();
    using Group = DynamicArray<int>;
    Index<Edition> avl(books, &Book::edition, std::make_unique<AVLTree<Edition, Group, NewestFirst>>());
    Index<Edition> sorted(books, &Book::edition, std::make_unique<SortedDictionary<Edition, Group, NewestFirst>>());
    Index<Edition>* indexes[] = {&avl, &sorted};

    for (auto* index : indexes) {
        EXPECT_EQ(index->Get({1961}), Positions({0, 4}));
        EXPECT_EQ(index->FindRange({1968}, {1959}), Positions({3, 0, 4}));
        EXPECT_TRUE(index->FindRange({1959}, {1968}).Empty());

        index->Add({1970}, Positions({5}));
        EXPECT_EQ(index->FindRange({1970}, {1961}), Positions({5, 3}));
        index->Remove({1968});
        EXPECT_EQ(index->FindRange({1970}, {1961}), Positions({5}));
    }
}

TEST(Dictionaries, IntegerKeysAndPositionsAreIndependent) {
    AVLTree<int, std::string> tree;
    SortedDictionary<int, std::string> sorted;
    IDictionary<int, std::string>* dictionaries[] = {&tree, &sorted};
    for (auto* dictionary : dictionaries) {
        ICollection<KeyValuePair<int, std::string>>& pairs = *dictionary;
        dictionary->Add(10, "ten");
        dictionary->Add(1, "one");
        dictionary->Add(5, "five");
        dictionary->Add(5, "duplicate");
        ASSERT_EQ(pairs.GetLength(), 3);
        EXPECT_EQ(dictionary->GetCount(), pairs.GetLength());
        EXPECT_TRUE(dictionary->ContainsKey(5));
        EXPECT_EQ(pairs.Get(1).key, 5);
        EXPECT_EQ(pairs.Get(1).value, "five");
        EXPECT_EQ(dictionary->GetByKey(1), "one");
        EXPECT_THROW(pairs.Get(-1), std::out_of_range);
        EXPECT_THROW(pairs.Get(3), std::out_of_range);
        EXPECT_THROW(dictionary->GetByKey(0), std::out_of_range);

        EXPECT_TRUE(dictionary->WithValue(5, [](std::string& value) { value += "!"; }));
        EXPECT_FALSE(dictionary->WithValue(4, [](std::string&) { FAIL(); }));
        std::string result;
        dictionary->ForEachInRange(1, 10, [&](int key, const std::string& value) {
            result += std::to_string(key) + value;
        });
        EXPECT_EQ(result, "1one5five!");
        dictionary->Remove(5);
        EXPECT_EQ(pairs.Get(1).key, 10);
        EXPECT_EQ(dictionary->Find(5), nullptr);
        EXPECT_FALSE(dictionary->ContainsKey(5));
        EXPECT_EQ(dictionary->GetCount(), 2);
        EXPECT_THROW(dictionary->Remove(5), std::out_of_range);
    }
}

TEST(Dictionaries, FactoriesPreserveOrderAndOwnIndependentValues) {
    struct Order {
        bool descending;
        bool operator()(int a, int b) const { return descending ? a > b : a < b; }
    };
    AVLTree<int, int, Order> tree(Order{true});
    SortedDictionary<int, int, Order> sorted(Order{true});
    IDictionary<int, int>* dictionaries[] = {&tree, &sorted};
    for (auto* dictionary : dictionaries) {
        dictionary->Add(1, 10);
        dictionary->Add(2, 20);
        std::unique_ptr<IDictionary<int, int>> copy(dictionary->Clone());
        std::unique_ptr<IDictionary<int, int>> empty(dictionary->CreateEmpty());
        EXPECT_EQ(copy->Get(0).key, 2);
        copy->WithValue(2, [](int& value) { ++value; });
        EXPECT_EQ(copy->GetByKey(2), 21);
        EXPECT_EQ(dictionary->GetByKey(2), 20);
        EXPECT_EQ(empty->GetCount(), 0);
        empty->Add(3, 30);
        empty->Add(4, 40);
        EXPECT_EQ(empty->Get(0).key, 4);
    }
}

TEST(Dictionaries, TreeCanLookUpKeysWithoutConstructingValues) {
    struct Label {
        explicit Label(int id) : id(id) {}
        int id;
    };
    AVLTree<int, Label> tree;
    for (int i = 0; i < 100; ++i) {
        tree.Add(i, Label(i + 10));
    }
    tree.Remove(50);
    EXPECT_TRUE(tree.IsBalanced());
    EXPECT_EQ(tree.GetByKey(49).id, 59);
    int total = 0;
    tree.ForEachInRange(49, 52, [&](int, const Label& label) { total += label.id; });
    EXPECT_EQ(total, 120);
}

TEST(Indexes, CommonIndexAcceptsEitherStorageAndCopiesGroups) {
    using Group = DynamicArray<int>;
    const auto books = SampleBooks();
    Index<std::string> index(books, &Book::author, std::make_unique<AVLTree<std::string, Group>>());
    Index<std::string> copy(index);
    Index<std::string> sorted(books, &Book::author, std::make_unique<SortedDictionary<std::string, Group>>());
    EXPECT_EQ(index.FindRange("A", "Z"), sorted.FindRange("A", "Z"));
    index.Remove("Lem");
    EXPECT_EQ(copy.Get("Lem"), Positions({0, 2}));
    copy = sorted;
    sorted.Remove("Lem");
    EXPECT_EQ(copy.Get("Lem"), Positions({0, 2}));
    EXPECT_THROW(Index<std::string>(nullptr), std::invalid_argument);
}

TEST(Dictionaries, BuildAccumulatesInSourceOrderForEachKey) {
    AVLTree<int, std::string> tree;
    SortedDictionary<int, std::string> sorted;
    IDictionary<int, std::string>* dictionaries[] = {&tree, &sorted};
    const int keys[] = {3, 1, 3, 2, 1, 3};
    auto keyAt = [&](int i) { return keys[i]; };
    auto append = [](std::string& value, int i) { value += std::to_string(i); };
    for (auto* dictionary : dictionaries) {
        dictionary->Build(6, keyAt, "#", append);
        ASSERT_EQ(dictionary->GetCount(), 3);
        EXPECT_EQ(dictionary->GetByKey(1), "#14");
        EXPECT_EQ(dictionary->GetByKey(2), "#3");
        EXPECT_EQ(dictionary->GetByKey(3), "#025");
        EXPECT_THROW(dictionary->Build(6, keyAt, "", append), std::invalid_argument);
        EXPECT_EQ(dictionary->GetByKey(3), "#025");
    }
}

TEST(Dictionaries, BuildDiscardsPartialResultsAndAllowsRetry) {
    AVLTree<int, int> tree;
    SortedDictionary<int, int> sorted;
    IDictionary<int, int>* dictionaries[] = {&tree, &sorted};
    auto keyAt = [](int i) { return i % 2; };
    auto fail = [](int& count, int i) {
        if (i == 3) {
            throw std::runtime_error("accumulation failed");
        }
        ++count;
    };
    for (auto* dictionary : dictionaries) {
        EXPECT_THROW(dictionary->Build(-1, keyAt, 0, fail), std::invalid_argument);
        EXPECT_THROW(dictionary->Build(4, keyAt, 0, fail), std::runtime_error);
        ASSERT_EQ(dictionary->GetCount(), 0);
        dictionary->Build(3, keyAt, 0, fail);
        EXPECT_EQ(dictionary->GetByKey(0), 2);
        EXPECT_EQ(dictionary->GetByKey(1), 1);
    }
}
