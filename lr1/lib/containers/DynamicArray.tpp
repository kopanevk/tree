#include <stdexcept>
#include <limits>
#include <type_traits>
#include <utility>

template <class T>
DynamicArray<T>::DynamicArray()
    : data_(), size_(0), capacity_(0) {
}

template <class T>
DynamicArray<T>::DynamicArray(int size)
    : size_(size), capacity_(size) {
    if (size < 0)
        throw std::invalid_argument("Count cannot be negative");
    if (size > 0)
        data_ = std::make_unique<T[]>(size);
}

template <class T>
DynamicArray<T>::DynamicArray(const T* items, int count)
    : DynamicArray(count) {
    if (items == nullptr && count > 0)
        throw std::invalid_argument("Items cannot be null");
    for (int i = 0; i < size_; ++i)
        data_[i] = items[i];
}

template <class T>
DynamicArray<T>::DynamicArray(const DynamicArray<T>& other)
    : DynamicArray(other.size_) {
    for (int i = 0; i < size_; ++i)
        data_[i] = other.data_[i];
}

template <class T>
DynamicArray<T>::DynamicArray(DynamicArray<T>&& other) noexcept
    : data_(std::move(other.data_)), size_(other.size_), capacity_(other.capacity_) {
    other.size_ = 0;
    other.capacity_ = 0;
}

template <class T>
DynamicArray<T>& DynamicArray<T>::operator=(const DynamicArray<T>& other) {
    if (this != &other) {
        DynamicArray<T> incoming(other);
        Swap(incoming);
    }
    return *this;
}

template <class T>
DynamicArray<T>& DynamicArray<T>::operator=(DynamicArray<T>&& other) noexcept {
    if (this != &other) {
        DynamicArray<T> incoming(std::move(other));
        Swap(incoming);
    }
    return *this;
}

template <class T>
DynamicArray<T>::~DynamicArray() = default;

template <class T>
void DynamicArray<T>::CheckIndex(int index) const {
    if (index < 0 || index >= size_)
        throw std::out_of_range("Index is out of range");
}

template <class T>
const T& DynamicArray<T>::Get(int index) const {
    CheckIndex(index);
    return data_[index];
}

template <class T>
int DynamicArray<T>::GetSize() const {
    return size_;
}

template <class T>
void DynamicArray<T>::Set(int index, const T& value) {
    CheckIndex(index);
    data_[index] = value;
}

template <class T>
void DynamicArray<T>::Append(T value) {
    if (size_ == capacity_) {
        constexpr int limit = std::numeric_limits<int>::max();
        if (size_ == limit)
            throw std::length_error("Array is too large");
        int newCapacity = capacity_ == 0 ? 1 : (capacity_ > limit / 2 ? limit : capacity_ * 2);
        auto expanded = std::make_unique<T[]>(newCapacity);
        expanded[size_] = std::move(value);
        for (int i = 0; i < size_; ++i) {
            if constexpr (std::is_nothrow_move_assignable_v<T> || !std::is_copy_assignable_v<T>)
                expanded[i] = std::move(data_[i]);
            else
                expanded[i] = data_[i];
        }
        data_ = std::move(expanded);
        capacity_ = newCapacity;
    } else {
        data_[size_] = std::move(value);
    }
    ++size_;
}

template <class T>
void DynamicArray<T>::Resize(int newSize) {
    if (newSize == size_)
        return;
    DynamicArray<T> resized(newSize);
    int toCopy = (newSize < size_) ? newSize : size_;
    for (int i = 0; i < toCopy; ++i)
        resized.data_[i] = data_[i];
    Swap(resized);
}

template <class T>
void DynamicArray<T>::Swap(DynamicArray<T>& other) noexcept {
    data_.swap(other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}


template <class T>
T& DynamicArray<T>::operator[](int index) {
    CheckIndex(index);
    return data_[index];
}

template <class T>
const T& DynamicArray<T>::operator[](int index) const {
    CheckIndex(index);
    return data_[index];
}

template <class T>
DynamicArray<T>::Enumerator::Enumerator(const DynamicArray<T>* array)
    : array_(array), index_(-1) {
}

template <class T>
bool DynamicArray<T>::Enumerator::MoveNext() {
    ++index_;
    return index_ < array_->GetSize();
}

template <class T>
const T& DynamicArray<T>::Enumerator::GetCurrent() const {
    if (index_ < 0 || index_ >= array_->GetSize())
        throw std::out_of_range("Enumerator is out of range");
    return array_->Get(index_);
}

template <class T>
void DynamicArray<T>::Enumerator::Reset() {
    index_ = -1;
}

template <class T>
IEnumerator<T>* DynamicArray<T>::GetEnumerator() const {
    return new Enumerator(this);
}
