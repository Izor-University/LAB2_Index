#ifndef INDEXES_HPP
#define INDEXES_HPP

#include "AVLTree.hpp"
#include "Comparators.hpp"
#include "IDictionary.hpp"
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <class Key, class Compare = Less<Key>>
class AvlIndex : public IDictionary<Key> {
    struct Entry {
        Key key;
        // Список позиций можно пополнять, так как порядок узлов зависит только от ключа.
        mutable DynamicArray<int> positions;
    };

    struct EntryCompare {
        Compare compare;

        bool operator()(const Entry& left, const Entry& right) const {
            return compare(left.key, right.key);
        }
    };

    AVLTree<Entry, EntryCompare> entries;

public:
    template <class Record, class GetKey>
    AvlIndex(const DynamicArray<Record>& records, GetKey getKey, Compare compare = Compare());

    int GetCount() const override;
    int GetCapacity() const override;
    void Add(const Key& key, const DynamicArray<int>& positions) override;
    void Remove(const Key& key) override;
    const DynamicArray<int>* Find(const Key& key) const override;
    DynamicArray<int> FindRange(const Key& lower, const Key& upper) const override;
};

template <class Key, class Compare = Less<Key>>
class SortedIndex : public IDictionary<Key> {
    struct Entry {
        Key key;
        DynamicArray<int> positions;
    };

    static_assert(std::is_nothrow_move_assignable_v<Entry>,
                  "SortedIndex shifts entries with nonthrowing move assignment");

    Compare compare;
    DynamicArray<Entry> entries;

    void SortPositions(DynamicArray<int>& order, DynamicArray<int>& buffer,
                       int begin, int end, const DynamicArray<Key>& keys) const;
    std::size_t LowerBound(const Key& key) const;

public:
    template <class Record, class GetKey>
    SortedIndex(const DynamicArray<Record>& records, GetKey getKey, Compare compare = Compare());

    int GetCount() const override;
    int GetCapacity() const override;
    void Add(const Key& key, const DynamicArray<int>& positions) override;
    void Remove(const Key& key) override;
    const DynamicArray<int>* Find(const Key& key) const override;
    DynamicArray<int> FindRange(const Key& lower, const Key& upper) const override;
};

#include "Indexes.tpp"
#endif // INDEXES_HPP
