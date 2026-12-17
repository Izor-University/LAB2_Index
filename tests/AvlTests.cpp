#include "AVLTree.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <stdexcept>
#include <utility>

struct TrackedValue {
    static int active;
    int value;
    explicit TrackedValue(int value = 0) : value(value) {
        ++active;
    }
    TrackedValue(const TrackedValue& other) : value(other.value) {
        ++active;
    }
    TrackedValue& operator=(const TrackedValue& other) {
        value = other.value;
        return *this;
    }
    ~TrackedValue() {
        --active;
    }
    bool operator<(const TrackedValue& other) const {
        return value < other.value;
    }
};
int TrackedValue::active = 0;

struct ThrowingCompare {
    bool operator()(int left, int right) const {
        if (left == 77 || right == 77) {
            throw std::invalid_argument("Invalid key");
        }
        return left < right;
    }
};

TEST(AvlTests, AllFourRotations) {
    const int values[4][3] = {{3, 2, 1}, {1, 2, 3}, {3, 1, 2}, {1, 3, 2}};
    for (int i = 0; i < 4; ++i) {
        AVLTreeBase<int> tree;
        for (int j = 0; j < 3; ++j) {
            tree.Insert(values[i][j]);
        }
        SCOPED_TRACE(i);
        EXPECT_TRUE(tree.IsBalanced());
        EXPECT_EQ(tree.GetHeight(), 2);
        EXPECT_EQ(tree.Values(TraversalOrder::RootLeftRight)[0], 2);
    }
}

TEST(AvlTests, SortedInputAndDeletionStayBalanced) {
    AVLTreeBase<int> tree;
    for (int i = 0; i < 10000; ++i) {
        tree.Insert(i);
    }
    EXPECT_EQ(tree.Size(), 10000u);
    EXPECT_LE(tree.GetHeight(), 20);
    EXPECT_TRUE(tree.IsBalanced());
    for (int i = 0; i < 10000; i += 2) {
        ASSERT_TRUE(tree.Erase(i));
    }
    EXPECT_EQ(tree.Size(), 5000u);
    EXPECT_TRUE(tree.IsBalanced());
    for (int i = 0; i < 10000; ++i) {
        EXPECT_EQ(tree.Contains(i), i % 2 != 0);
    }
    for (int i = 1; i < 10000; i += 2) {
        ASSERT_TRUE(tree.Erase(i));
    }
    EXPECT_EQ(tree.GetHeight(), 0);
    EXPECT_TRUE(tree.IsBalanced());
}

TEST(AvlTests, OperationsMatchIndependentModel) {
    bool present[201] = {};
    AVLTreeBase<int> tree;
    unsigned int state = 12345;
    for (int step = 0; step < 3000; ++step) {
        SCOPED_TRACE(step);
        state = state * 1664525u + 1013904223u;
        int value = static_cast<int>((state >> 8) % 201);
        if (step % 3 == 0) {
            EXPECT_EQ(tree.Erase(value), present[value]);
            present[value] = false;
        } else {
            tree.Insert(value);
            present[value] = true;
        }
        ASSERT_TRUE(tree.IsBalanced());
        DynamicArray<int> values = tree.Values();
        int position = 0;
        for (int expected = 0; expected <= 200; ++expected) {
            EXPECT_EQ(tree.Contains(expected), present[expected]);
            if (present[expected]) {
                ASSERT_LT(position, values.GetSize());
                EXPECT_EQ(values[static_cast<std::size_t>(position++)], expected);
            }
        }
        EXPECT_EQ(position, values.GetSize());
    }
}

TEST(AvlTests, SubtreeTraversalAndFunctionalOperations) {
    AVLTreeBase<int> tree;
    for (int value : {4, 2, 6, 1, 3, 5, 7}) {
        tree.Insert(value);
    }
    AVLTreeBase<int> sub = tree.Subtree(2);
    EXPECT_EQ(sub.Size(), 3u);
    EXPECT_TRUE(tree.ContainsSubtree(sub));
    sub.Insert(0);
    EXPECT_FALSE(tree.Contains(0));
    EXPECT_THROW(tree.Subtree(100), std::out_of_range);
    EXPECT_EQ(tree.Values(TraversalOrder::RootLeftRight)[0], 4);
    EXPECT_EQ(tree.Values(TraversalOrder::RightLeftRoot)[6], 4);
    auto mapped = tree.Map([](int value) { return value * value; });
    EXPECT_TRUE(mapped.Contains(49));
    auto filtered = tree.Where([](int value) { return value % 2 == 0; });
    EXPECT_EQ(filtered.Size(), 3u);
    EXPECT_EQ(tree.Reduce(0, [](int value, int sum) { return value + sum; }), 28);
    EXPECT_TRUE(mapped.IsBalanced());
    EXPECT_TRUE(filtered.IsBalanced());
}

TEST(AvlTests, AllSixTraversalOrders) {
    AVLTreeBase<int> tree;
    for (int value : {4, 2, 6, 1, 3, 5, 7}) {
        tree.Insert(value);
    }
    const int expected[6][7] = {{4, 2, 1, 3, 6, 5, 7}, {4, 6, 7, 5, 2, 3, 1}, {1, 2, 3, 4, 5, 6, 7},
                                {1, 3, 2, 5, 7, 6, 4}, {7, 6, 5, 4, 3, 2, 1}, {7, 5, 6, 3, 1, 2, 4}};
    for (int order = 1; order <= 6; ++order) {
        SCOPED_TRACE(order);
        DynamicArray<int> values = tree.Values(static_cast<TraversalOrder>(order));
        ASSERT_EQ(values.GetSize(), 7);
        for (int i = 0; i < 7; ++i) {
            EXPECT_EQ(values[static_cast<std::size_t>(i)], expected[order - 1][i]);
        }
    }
    EXPECT_THROW(tree.Values(static_cast<TraversalOrder>(0)), std::invalid_argument);
}

TEST(AvlTests, SerializationPreservesTreeAndRejectsUnbalancedInput) {
    AVLTreeBase<int> tree;
    for (int value : {4, 2, 6, 1, 3, 5, 7}) {
        tree.Insert(value);
    }
    EXPECT_TRUE(AVLTreeBase<int>::Deserialize(tree.Serialize()) == tree);
    for (int i = 1; i <= 6; ++i) {
        TraversalOrder order = static_cast<TraversalOrder>(i);
        auto restored = AVLTreeBase<int>::DeserializeTraversal(tree.SerializeTraversal(order), order);
        EXPECT_TRUE(restored == tree);
        EXPECT_TRUE(restored.IsBalanced());
    }
    EXPECT_THROW(AVLTreeBase<int>::Deserialize("N 1 1 # N 1 2 # N 1 3 # # "), std::invalid_argument);
    EXPECT_THROW(AVLTreeBase<int>::Deserialize("N 1 2 N 1 3 # # # "), std::invalid_argument);
    EXPECT_THROW(AVLTreeBase<int>::Deserialize("N 1 2 #"), std::invalid_argument);
    EXPECT_THROW(AVLTreeBase<int>::DeserializeTraversal(tree.SerializeTraversal(TraversalOrder::RootLeftRight),
                                                    TraversalOrder::RootRightLeft),
                 std::invalid_argument);
}

TEST(AvlTests, CopyMoveAndIndex) {
    AVLTreeBase<int> tree;
    tree.Insert(2);
    tree.Insert(1);
    tree.Insert(3);
    AVLTreeBase<int> copy(tree);
    copy.Erase(2);
    EXPECT_TRUE(tree.Contains(2));
    EXPECT_EQ(tree[0], 1);
    EXPECT_THROW(tree[-1], std::out_of_range);
    AVLTreeBase<int> moved(std::move(copy));
    EXPECT_EQ(moved.Size(), 2u);
    EXPECT_EQ(copy.Size(), 0u);
    EXPECT_TRUE(moved.IsBalanced());
}

TEST(AvlTests, RemovalAndCopyDestroyAllValues) {
    ASSERT_EQ(TrackedValue::active, 0);
    {
        AVLTreeBase<TrackedValue> tree;
        for (int i = 0; i < 100; ++i) {
            tree.Insert(TrackedValue(i));
        }
        AVLTreeBase<TrackedValue> copy = tree;
        for (int i = 0; i < 100; i += 2) {
            ASSERT_TRUE(copy.Erase(TrackedValue(i)));
        }
        EXPECT_TRUE(copy.IsBalanced());
        EXPECT_TRUE(tree.IsBalanced());
    }
    EXPECT_EQ(TrackedValue::active, 0);
}

TEST(AvlTests, InvalidKeyAndFailedMapDoNotChangeTree) {
    AVLTreeBase<int, ThrowingCompare> tree;
    tree.Insert(1);
    tree.Insert(2);
    tree.Insert(3);
    EXPECT_THROW(tree.Insert(77), std::invalid_argument);
    EXPECT_THROW(tree.Erase(77), std::invalid_argument);
    EXPECT_THROW(tree.Map([](int value) {
        if (value == 2) {
            throw std::invalid_argument("Failed map");
        }
        return value;
    }),
                 std::invalid_argument);
    EXPECT_EQ(tree.Size(), 3u);
    EXPECT_TRUE(tree.Contains(1));
    EXPECT_TRUE(tree.Contains(2));
    EXPECT_TRUE(tree.Contains(3));
    EXPECT_TRUE(tree.IsBalanced());
}

TEST(AvlTests, RepeatedRemovalOfRootKeepsInvariants) {
    AVLTreeBase<int> tree;
    for (int value = 0; value < 1000; ++value) {
        tree.Insert(value);
    }
    for (int remaining = 1000; remaining > 0; --remaining) {
        int root = tree.Values(TraversalOrder::RootLeftRight)[0];
        ASSERT_TRUE(tree.Erase(root));
        EXPECT_EQ(tree.Size(), static_cast<std::size_t>(remaining - 1));
        ASSERT_TRUE(tree.IsBalanced());
        EXPECT_FALSE(tree.Contains(root));
    }
}

TEST(AvlTests, ExcessiveSerializedDepthIsRejected) {
    std::ostringstream output;
    for (int i = 0; i < 70; ++i) {
        std::ostringstream number;
        number << i;
        output << "N ";
        WriteValue(output, number.str());
        output << "# ";
    }
    output << "# ";
    EXPECT_THROW(AVLTreeBase<int>::Deserialize(output.str()), std::invalid_argument);
}
