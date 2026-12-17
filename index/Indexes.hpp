#ifndef INDEXES_HPP
#define INDEXES_HPP

#include "AVLTree.hpp"
#include "Comparators.hpp"
#include "DictionaryBase.hpp"
#include "IDictionary.hpp"
#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <class Key, class Value, class Compare = Less<Key>>
class SortedDictionary : public DictionaryBase<Key, Value> {
    using Dictionary = DictionaryBase<Key, Value>;
public:
    using typename Dictionary::Entry;

private:
    static_assert(std::is_nothrow_move_assignable_v<Entry>,
                  "SortedDictionary shifts entries with nonthrowing move assignment");

    Compare compare;
    DynamicArray<Entry> entries;

    void SortPositions(DynamicArray<int>& order, DynamicArray<int>& buffer,
                       int begin, int end, const DynamicArray<Key>& keys) const;
    std::size_t LowerBound(const Key& key) const;
    bool Matches(std::size_t position, const Key& key) const;

public:
    explicit SortedDictionary(Compare compare = Compare()) : compare(std::move(compare)) {}

    int GetLength() const override { return entries.GetSize(); }
    int GetCapacity() const override { return entries.GetCapacity(); }
    const Entry& Get(int index) const override;
    SortedDictionary* CreateEmpty() const override { return new SortedDictionary(compare); }
    SortedDictionary* Clone() const override { return new SortedDictionary(*this); }

    void Build(int count, const typename Dictionary::KeyAt& keyAt, const Value& initial,
               const typename Dictionary::Accumulate& accumulate) override;
    void Add(const Key& key, const Value& value) override;
    void Remove(const Key& key) override;
    const Value* Find(const Key& key) const override;
    bool WithValue(const Key& key, const typename Dictionary::ValueAction& action) override;
    void ForEachInRange(const Key& lower, const Key& upper,
                        const typename Dictionary::RangeVisitor& visit) const override;
};

// Индекс связывает каждый ключ с позициями записей в исходном массиве.
template <class Key>
class Index final {
    using Positions = DynamicArray<int>;
    using Dictionary = IDictionary<Key, Positions>;
    std::unique_ptr<Dictionary> dictionary;

public:
    explicit Index(std::unique_ptr<Dictionary> storage);
    template <class Record, class GetKey>
    Index(const DynamicArray<Record>& records, GetKey getKey, std::unique_ptr<Dictionary> storage);
    Index(const Index& other) : dictionary(other.dictionary->Clone()) {}
    Index& operator=(const Index& other);
    Index(Index&&) noexcept = default;
    Index& operator=(Index&&) noexcept = default;

    int GetCount() const { return dictionary->GetCount(); }
    int GetCapacity() const { return dictionary->GetCapacity(); }
    void Add(const Key& key, const Positions& positions) { dictionary->Add(key, positions); }
    void Remove(const Key& key) { dictionary->Remove(key); }
    bool ContainsKey(const Key& key) const { return dictionary->ContainsKey(key); }
    const Positions& Get(const Key& key) const { return dictionary->GetByKey(key); }
    const Positions* Find(const Key& key) const { return dictionary->Find(key); }
    Positions FindRange(const Key& lower, const Key& upper) const;
};

#include "Indexes.tpp"
#endif // INDEXES_HPP
