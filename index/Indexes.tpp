inline void AppendIndexPositions(DynamicArray<int>& result, const DynamicArray<int>& positions) {
    for (int position : positions) {
        result.PushBack(position);
    }
}

// --- Индекс на АВЛ-дереве ---
template <class Key, class Compare>
template <class Record, class GetKey>
AvlIndex<Key, Compare>::AvlIndex(const DynamicArray<Record>& records, GetKey getKey,
                                 Compare compare)
    : entries(EntryCompare{std::move(compare)}) {
    for (int position = 0; position < records.GetSize(); ++position) {
        Entry entry{std::invoke(getKey, records[position]), {}};
        const Entry* existing = entries.Find(entry);
        if (existing) {
            existing->positions.PushBack(position);
        } else {
            entry.positions.PushBack(position);
            entries.Insert(entry);
        }
    }
}

template <class Key, class Compare>
int AvlIndex<Key, Compare>::GetCount() const {
    return entries.GetLength();
}

template <class Key, class Compare>
int AvlIndex<Key, Compare>::GetCapacity() const {
    return std::numeric_limits<int>::max();
}

template <class Key, class Compare>
void AvlIndex<Key, Compare>::Add(const Key& key, const DynamicArray<int>& positions) {
    entries.Insert({key, positions});
}

template <class Key, class Compare>
void AvlIndex<Key, Compare>::Remove(const Key& key) {
    if (!entries.Erase({key, {}})) {
        throw std::out_of_range("Ключ отсутствует в индексе");
    }
}

template <class Key, class Compare>
const DynamicArray<int>* AvlIndex<Key, Compare>::Find(const Key& key) const {
    const Entry* entry = entries.Find({key, {}});
    return entry ? &entry->positions : nullptr;
}

template <class Key, class Compare>
DynamicArray<int> AvlIndex<Key, Compare>::FindRange(const Key& lower, const Key& upper) const {
    DynamicArray<int> result;
    entries.ForEachInRange(Entry{lower, {}}, Entry{upper, {}}, [&result](const Entry& entry) {
        AppendIndexPositions(result, entry.positions);
    });
    return result;
}

// --- Индекс на отсортированном массиве ---
template <class Key, class Compare>
template <class Record, class GetKey>
SortedIndex<Key, Compare>::SortedIndex(const DynamicArray<Record>& records, GetKey getKey,
                                       Compare keyCompare)
    : compare(std::move(keyCompare)) {
    const int count = records.GetSize();
    DynamicArray<Key> keys;
    keys.Reserve(count);
    DynamicArray<int> order(count);
    DynamicArray<int> buffer(count);
    for (int i = 0; i < count; ++i) {
        keys.PushBack(std::invoke(getKey, records[i]));
        compare(keys[i], keys[i]);
        order[i] = i;
    }

    SortPositions(order, buffer, 0, count, keys);
    for (int position : order) {
        const Key& key = keys[position];
        if (entries.Empty() || compare(entries.Back().key, key)) {
            entries.PushBack({key, {}});
        }
        entries.Back().positions.PushBack(position);
    }
}

template <class Key, class Compare>
void SortedIndex<Key, Compare>::SortPositions(DynamicArray<int>& order, DynamicArray<int>& buffer,
                                             int begin, int end, const DynamicArray<Key>& keys) const {
    if (end - begin < 2) {
        return;
    }
    int middle = begin + (end - begin) / 2;
    SortPositions(order, buffer, begin, middle, keys);
    SortPositions(order, buffer, middle, end, keys);
    if (!compare(keys[order[middle]], keys[order[middle - 1]])) {
        return;
    }

    int left = begin;
    int right = middle;
    for (int i = begin; i < end; ++i) {
        if (right == end ||
            (left < middle && !compare(keys[order[right]], keys[order[left]]))) {
            buffer[i] = order[left++];
        } else {
            buffer[i] = order[right++];
        }
    }
    for (int i = begin; i < end; ++i) {
        order[i] = buffer[i];
    }
}

template <class Key, class Compare>
std::size_t SortedIndex<Key, Compare>::LowerBound(const Key& key) const {
    compare(key, key);
    std::size_t first = 0;
    std::size_t last = entries.Size();
    while (first < last) {
        std::size_t middle = first + (last - first) / 2;
        if (compare(entries[middle].key, key)) {
            first = middle + 1;
        } else {
            last = middle;
        }
    }
    return first;
}

template <class Key, class Compare>
int SortedIndex<Key, Compare>::GetCount() const {
    return entries.GetSize();
}

template <class Key, class Compare>
int SortedIndex<Key, Compare>::GetCapacity() const {
    return entries.GetCapacity();
}

template <class Key, class Compare>
void SortedIndex<Key, Compare>::Add(const Key& key, const DynamicArray<int>& positions) {
    std::size_t position = LowerBound(key);
    if (position < entries.Size() && !compare(key, entries[position].key)) {
        return;
    }
    Entry entry{key, positions};
    entries.PushBack({});
    for (std::size_t i = entries.Size() - 1; i > position; --i) {
        entries[i] = std::move(entries[i - 1]);
    }
    entries[position] = std::move(entry);
}

template <class Key, class Compare>
void SortedIndex<Key, Compare>::Remove(const Key& key) {
    std::size_t position = LowerBound(key);
    if (position == entries.Size() || compare(key, entries[position].key)) {
        throw std::out_of_range("Ключ отсутствует в индексе");
    }
    Entry empty{};
    for (std::size_t i = position + 1; i < entries.Size(); ++i) {
        entries[i - 1] = std::move(entries[i]);
    }
    entries.Back() = std::move(empty);
    entries.PopBack();
}

template <class Key, class Compare>
const DynamicArray<int>* SortedIndex<Key, Compare>::Find(const Key& key) const {
    std::size_t position = LowerBound(key);
    if (position == entries.Size() || compare(key, entries[position].key)) {
        return nullptr;
    }
    return &entries[position].positions;
}

template <class Key, class Compare>
DynamicArray<int> SortedIndex<Key, Compare>::FindRange(const Key& lower, const Key& upper) const {
    DynamicArray<int> result;
    std::size_t begin = LowerBound(lower);
    std::size_t end = LowerBound(upper);
    for (std::size_t i = begin; i < end; ++i) {
        AppendIndexPositions(result, entries[i].positions);
    }
    return result;
}
