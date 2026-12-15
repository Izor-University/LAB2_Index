#ifndef IDICTIONARY_HPP
#define IDICTIONARY_HPP

#include "DynamicArray.hpp"
#include <stdexcept>

template <class Key>
class IDictionary {
public:
    virtual ~IDictionary() = default;
    virtual int GetCount() const = 0;
    virtual int GetCapacity() const = 0;
    virtual void Add(const Key& key, const DynamicArray<int>& positions) = 0;
    virtual void Remove(const Key& key) = 0;
    virtual const DynamicArray<int>* Find(const Key& key) const = 0;
    // Полуоткрытый диапазон в порядке компаратора.
    virtual DynamicArray<int> FindRange(const Key& lower, const Key& upper) const = 0;

    bool ContainsKey(const Key& key) const {
        return Find(key) != nullptr;
    }

    const DynamicArray<int>& Get(const Key& key) const {
        const DynamicArray<int>* positions = Find(key);
        if (!positions) {
            throw std::out_of_range("Ключ отсутствует в индексе");
        }
        return *positions;
    }
};

#endif // IDICTIONARY_HPP
