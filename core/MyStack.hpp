#ifndef MY_STACK_HPP
#define MY_STACK_HPP

#include "DynamicArray.hpp"

template <class T>
class MyStack {
private:
    DynamicArray<T> items;

public:
    void Push(const T& value) {
        items.PushBack(value);
    }
    void Pop() {
        items.PopBack();
    }
    T& Top() {
        return items.Back();
    }
    bool IsEmpty() const {
        return items.Empty();
    }
    int GetLength() const {
        return items.GetSize();
    }
};

#endif // MY_STACK_HPP
