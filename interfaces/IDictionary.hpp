#ifndef IDICTIONARY_HPP
#define IDICTIONARY_HPP

#include "ICollection.hpp"
#include "KeyValuePair.hpp"
#include <functional>

template <class Key, class Value>
class IDictionary : public ICollection<KeyValuePair<Key, Value>> {
public:
    using Entry = KeyValuePair<Key, Value>;
    using KeyAt = std::function<Key(int)>;
    using Accumulate = std::function<void(Value&, int)>;
    using ValueAction = std::function<void(Value&)>;
    using RangeVisitor = std::function<void(const Key&, const Value&)>;

    IDictionary* CreateEmpty() const override = 0;
    IDictionary* Clone() const override = 0;
    virtual int GetCount() const = 0;
    virtual int GetCapacity() const = 0;

    // Для каждого ключа берём копию initial и обрабатываем номера его записей
    // в исходном порядке. При ошибке построения словарь остаётся пустым.
    virtual void Build(int count, const KeyAt& keyAt, const Value& initial,
                       const Accumulate& accumulate) = 0;
    virtual void Add(const Key& key, const Value& value) = 0;
    virtual void Remove(const Key& key) = 0;
    virtual const Value* Find(const Key& key) const = 0;
    virtual bool ContainsKey(const Key& key) const = 0;
    // Get(int) возвращает пару по номеру, даже если ключ тоже целочисленный.
    virtual const Value& GetByKey(const Key& key) const = 0;

    // Обработчики не должны менять структуру словаря во время вызова.
    virtual bool WithValue(const Key& key, const ValueAction& action) = 0;
    // Полуоткрытый диапазон [lower, upper) в порядке компаратора.
    virtual void ForEachInRange(const Key& lower, const Key& upper, const RangeVisitor& visit) const = 0;
};

#endif // IDICTIONARY_HPP
