#include "Indexes.hpp"

#include <gtest/gtest.h>
#include <initializer_list>
#include <string>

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
    const AvlIndex<std::string> avl(books, &Book::author);
    const SortedIndex<std::string> sorted(books, &Book::author);
    const IDictionary<std::string>* indexes[] = {&avl, &sorted};

    for (const auto* index : indexes) {
        EXPECT_EQ(index->GetCount(), 4);
        EXPECT_EQ(index->Get("Lem"), Positions({0, 2}));
        EXPECT_FALSE(index->ContainsKey("Tolkien"));
        EXPECT_EQ(index->FindRange("Asimov", "Lem"), Positions({1, 3, 4}));
    }
}

TEST(Indexes, UsesCustomOrderForLookupAndRange) {
    const auto books = SampleBooks();
    AvlIndex<Edition, NewestFirst> avl(books, &Book::edition);
    SortedIndex<Edition, NewestFirst> sorted(books, &Book::edition);
    IDictionary<Edition>* indexes[] = {&avl, &sorted};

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
