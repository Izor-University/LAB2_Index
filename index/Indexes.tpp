// --- Словарь на отсортированном массиве ---
template <class Key, class Value, class Compare>
void SortedDictionary<Key, Value, Compare>::Build(
    int count, const typename Dictionary::KeyAt& keyAt, const Value& initial,
    const typename Dictionary::Accumulate& accumulate) {
    this->CheckBuild(count);
    DynamicArray<Key> keys;
    keys.Reserve(count);
    DynamicArray<int> order(count);
    DynamicArray<int> buffer(count);
    for (int i = 0; i < count; ++i) {
        keys.PushBack(keyAt(i));
        compare(keys[i], keys[i]);
        order[i] = i;
    }

    // Устойчивое слияние сохраняет исходный порядок записей с равными ключами.
    SortPositions(order, buffer, 0, count, keys);
    DynamicArray<Entry> groups;
    for (int i : order) {
        const Key& key = keys[i];
        if (groups.Empty() || compare(groups.Back().key, key)) {
            groups.PushBack({key, initial});
        }
        accumulate(groups.Back().value, i);
    }
    entries = std::move(groups);
}

template <class Key, class Value, class Compare>
void SortedDictionary<Key, Value, Compare>::SortPositions(
    DynamicArray<int>& order, DynamicArray<int>& buffer, int begin, int end, const DynamicArray<Key>& keys) const {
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

template <class Key, class Value, class Compare>
const typename SortedDictionary<Key, Value, Compare>::Entry&
SortedDictionary<Key, Value, Compare>::Get(int index) const {
    if (index < 0 || index >= GetLength()) {
        throw std::out_of_range("Недопустимый номер пары");
    }
    return entries.Get(index);
}

template <class Key, class Value, class Compare>
std::size_t SortedDictionary<Key, Value, Compare>::LowerBound(const Key& key) const {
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

template <class Key, class Value, class Compare>
bool SortedDictionary<Key, Value, Compare>::Matches(std::size_t position, const Key& key) const {
    return position < entries.Size() && !compare(key, entries[position].key);
}

template <class Key, class Value, class Compare>
void SortedDictionary<Key, Value, Compare>::Add(const Key& key, const Value& value) {
    std::size_t position = LowerBound(key);
    if (Matches(position, key)) {
        return;
    }
    Entry entry{key, value};
    entries.PushBack({});
    for (std::size_t i = entries.Size() - 1; i > position; --i) {
        entries[i] = std::move(entries[i - 1]);
    }
    entries[position] = std::move(entry);
}

template <class Key, class Value, class Compare>
void SortedDictionary<Key, Value, Compare>::Remove(const Key& key) {
    std::size_t position = LowerBound(key);
    if (!Matches(position, key)) {
        throw std::out_of_range("Ключ отсутствует в словаре");
    }
    Entry empty{};
    for (std::size_t i = position + 1; i < entries.Size(); ++i) {
        entries[i - 1] = std::move(entries[i]);
    }
    entries.Back() = std::move(empty);
    entries.PopBack();
}

template <class Key, class Value, class Compare>
const Value* SortedDictionary<Key, Value, Compare>::Find(const Key& key) const {
    std::size_t position = LowerBound(key);
    return Matches(position, key) ? &entries[position].value : nullptr;
}

template <class Key, class Value, class Compare>
bool SortedDictionary<Key, Value, Compare>::WithValue(const Key& key,
                                                     const typename Dictionary::ValueAction& action) {
    std::size_t position = LowerBound(key);
    if (!Matches(position, key)) {
        return false;
    }
    action(entries[position].value);
    return true;
}

template <class Key, class Value, class Compare>
void SortedDictionary<Key, Value, Compare>::ForEachInRange(
    const Key& lower, const Key& upper, const typename Dictionary::RangeVisitor& visit) const {
    std::size_t begin = LowerBound(lower);
    std::size_t end = LowerBound(upper);
    for (std::size_t i = begin; i < end; ++i) {
        visit(entries[i].key, entries[i].value);
    }
}

// --- Общие операции индекса ---
template <class Key>
Index<Key>::Index(std::unique_ptr<Dictionary> storage) : dictionary(std::move(storage)) {
    if (!dictionary) {
        throw std::invalid_argument("Для индекса нужен словарь");
    }
}

template <class Key>
template <class Record, class GetKey>
Index<Key>::Index(const DynamicArray<Record>& records, GetKey getKey, std::unique_ptr<Dictionary> storage)
    : Index(std::move(storage)) {
    dictionary->Build(records.GetSize(),
                      [&](int i) -> Key { return std::invoke(getKey, records[i]); },
                      Positions{}, [](Positions& group, int i) { group.PushBack(i); });
}

template <class Key>
Index<Key>& Index<Key>::operator=(const Index& other) {
    if (this != &other) {
        dictionary.reset(other.dictionary->Clone());
    }
    return *this;
}

template <class Key>
DynamicArray<int> Index<Key>::FindRange(const Key& lower, const Key& upper) const {
    Positions result;
    dictionary->ForEachInRange(lower, upper, [&result](const Key&, const Positions& group) {
        for (int position : group) {
            result.PushBack(position);
        }
    });
    return result;
}
