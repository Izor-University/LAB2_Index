// --- Конструкторы ---
template <class T>
DynamicArray<T>::DynamicArray() : data(nullptr), size(0), capacity(0) {}

template <class T>
DynamicArray<T>::DynamicArray(int size) : size(size), capacity(size) {
    if (size < 0) {
        throw IndexOutOfRange("Error: Size cannot be negative!");
    }
    data = (this->capacity > 0) ? new T[this->capacity]() : nullptr;
}

template <class T>
DynamicArray<T>::DynamicArray(T* items, int count) : size(count), capacity(count) {
    if (count < 0) {
        throw IndexOutOfRange("Error: Count cannot be negative!");
    }
    if (count > 0 && items == nullptr) {
        throw IndexOutOfRange("Error: Items cannot be null!");
    }
    std::unique_ptr<T[]> newData(this->capacity > 0 ? new T[this->capacity]() : nullptr);
    for (int i = 0; i < this->size; ++i) {
        newData[i] = items[i];
    }
    data = newData.release();
}

// --- Копирующий и Move конструкторы ---
template <class T>
DynamicArray<T>::DynamicArray(const DynamicArray<T>& other) : size(other.size), capacity(other.capacity) {
    std::unique_ptr<T[]> newData(this->capacity > 0 ? new T[this->capacity]() : nullptr);
    for (int i = 0; i < this->size; ++i) {
        newData[i] = other.data[i];
    }
    data = newData.release();
}

template <class T>
DynamicArray<T>::DynamicArray(DynamicArray<T>&& other) noexcept
    : data(other.data), size(other.size), capacity(other.capacity) {
    other.data = nullptr;
    other.size = 0;
    other.capacity = 0;
}

// --- Деструктор ---
template <class T>
DynamicArray<T>::~DynamicArray() {
    delete[] data;
}

// --- Операторы присваивания ---
template <class T>
DynamicArray<T>& DynamicArray<T>::operator=(const DynamicArray<T>& other) {
    if (this != &other) {
        DynamicArray<T> temp(other);

        T* tempData = data;
        data = temp.data;
        temp.data = tempData;

        int tempSize = size;
        size = temp.size;
        temp.size = tempSize;

        int tempCapacity = capacity;
        capacity = temp.capacity;
        temp.capacity = tempCapacity;
    }
    return *this;
}

template <class T>
DynamicArray<T>& DynamicArray<T>::operator=(DynamicArray<T>&& other) noexcept {
    if (this != &other) {
        delete[] data;

        data = other.data;
        size = other.size;
        capacity = other.capacity;

        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
    }
    return *this;
}

// --- Декомпозиция ---
template <class T>
const T& DynamicArray<T>::Get(int index) const {
    if (index < 0 || index >= size) {
        throw IndexOutOfRange("Error: Index out of range in Get()!");
    }
    return data[index];
}

template <class T>
int DynamicArray<T>::GetSize() const {
    return size;
}

template <class T>
int DynamicArray<T>::GetCapacity() const {
    return capacity;
}

// --- Операции ---
template <class T>
void DynamicArray<T>::Set(int index, const T& value) {
    if (index < 0 || index >= size) {
        throw IndexOutOfRange("Error: Index out of range in Set()!");
    }
    data[index] = value;
}

template <class T>
void DynamicArray<T>::RemoveAt(int index) {
    if (index < 0 || index >= size) {
        throw IndexOutOfRange("Error: Index out of range in RemoveAt()!");
    }
    for (int i = index; i < size - 1; ++i) {
        data[i] = data[i + 1];
    }
    size--;
}

template <class T>
void DynamicArray<T>::Resize(int newSize) {
    if (newSize < 0) {
        throw IndexOutOfRange("Error: New size cannot be negative!");
    }

    if (newSize <= capacity) {
        if (newSize > size) {
            for (int i = size; i < newSize; ++i) {
                data[i] = T();
            }
        }
        size = newSize;
        return;
    }

    int newCapacity = (capacity == 0) ? 1 : capacity;
    if (capacity > 0 && capacity <= std::numeric_limits<int>::max() / 2) {
        newCapacity = capacity * 2;
    }
    if (newCapacity < newSize) {
        newCapacity = newSize;
    }

    std::unique_ptr<T[]> newData(new T[newCapacity]());
    for (int i = 0; i < size; ++i) {
        newData[i] = data[i];
    }

    delete[] data;
    data = newData.release();
    size = newSize;
    capacity = newCapacity;
}

// --- Фабрика итератора ---
template <class T>
IEnumerator<T>* DynamicArray<T>::GetEnumerator() const {
    return new Enumerator(this);
}

// --- Дополнительные операции для обходов и собственного стека ---
template <class T>
std::size_t DynamicArray<T>::Size() const {
    return static_cast<std::size_t>(size);
}
template <class T>
bool DynamicArray<T>::Empty() const {
    return size == 0;
}
template <class T>
T& DynamicArray<T>::operator[](std::size_t index) {
    if (index >= Size()) {
        throw IndexOutOfRange("Error: Index out of range!");
    }
    return data[index];
}
template <class T>
const T& DynamicArray<T>::operator[](std::size_t index) const {
    if (index >= Size()) {
        throw IndexOutOfRange("Error: Index out of range!");
    }
    return data[index];
}
template <class T>
T* DynamicArray<T>::begin() {
    return data;
}
template <class T>
T* DynamicArray<T>::end() {
    return size == 0 ? data : data + size;
}
template <class T>
const T* DynamicArray<T>::begin() const {
    return data;
}
template <class T>
const T* DynamicArray<T>::end() const {
    return size == 0 ? data : data + size;
}
template <class T>
T& DynamicArray<T>::Back() {
    if (size == 0) {
        throw EmptyCollectionError("Error: Array is empty!");
    }
    return data[size - 1];
}
template <class T>
void DynamicArray<T>::Reserve(std::size_t newCapacity) {
    if (newCapacity <= static_cast<std::size_t>(capacity)) {
        return;
    }
    if (newCapacity > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw IndexOutOfRange("Error: Array capacity is too large!");
    }
    std::unique_ptr<T[]> newData(new T[newCapacity]());
    for (int i = 0; i < size; ++i) {
        newData[i] = data[i];
    }
    delete[] data;
    data = newData.release();
    capacity = static_cast<int>(newCapacity);
}
template <class T>
void DynamicArray<T>::PushBack(const T& value) {
    if (size == capacity) {
        T saved = value;
        std::size_t limit = static_cast<std::size_t>(std::numeric_limits<int>::max());
        if (static_cast<std::size_t>(capacity) == limit) {
            throw IndexOutOfRange("Error: Array is full!");
        }
        std::size_t next = capacity == 0 ? 4 : static_cast<std::size_t>(capacity) * 2;
        if (next > limit) {
            next = limit;
        }
        Reserve(next);
        data[size] = saved;
    } else {
        data[size] = value;
    }
    ++size;
}
template <class T>
void DynamicArray<T>::PopBack() {
    if (size == 0) {
        throw EmptyCollectionError("Error: Array is empty!");
    }
    --size;
}
template <class T>
bool DynamicArray<T>::operator==(const DynamicArray<T>& other) const {
    if (size != other.size) {
        return false;
    }
    for (int i = 0; i < size; ++i) {
        if (!(data[i] == other.data[i])) {
            return false;
        }
    }
    return true;
}
