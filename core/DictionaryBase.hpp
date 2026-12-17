#ifndef DICTIONARY_BASE_HPP
#define DICTIONARY_BASE_HPP

#include "IDictionary.hpp"
#include <stdexcept>

template <class Key, class Value>
class DictionaryBase : public IDictionary<Key, Value> {
public:
    int GetCount() const override { return this->GetLength(); }
    bool ContainsKey(const Key& key) const override { return this->Find(key) != nullptr; }

    const Value& GetByKey(const Key& key) const override {
        const Value* value = this->Find(key);
        if (!value) {
            throw std::out_of_range("Ключ отсутствует в словаре");
        }
        return *value;
    }

protected:
    void CheckBuild(int count) const {
        if (count < 0 || GetCount() != 0) {
            throw std::invalid_argument("Для построения нужен пустой словарь и неотрицательный размер");
        }
    }
};

#endif // DICTIONARY_BASE_HPP
