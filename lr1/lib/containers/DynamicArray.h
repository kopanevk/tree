#pragma once

#include "../interfaces/IEnumerator.h"
#include <memory>

template <class T>
class DynamicArray {
private:
    std::unique_ptr<T[]> data_;
    int size_;
    int capacity_;

    void CheckIndex(int index) const;

public:
    DynamicArray();
    DynamicArray(int size);
    DynamicArray(const T* items, int count);
    DynamicArray(const DynamicArray<T>& other);
    DynamicArray(DynamicArray<T>&& other) noexcept;

    DynamicArray<T>& operator=(const DynamicArray<T>& other);
    DynamicArray<T>& operator=(DynamicArray<T>&& other) noexcept;

    ~DynamicArray();

    const T& Get(int index) const;
    int GetSize() const;
    void Set(int index, const T& value);
    void Append(T value);
    void Resize(int newSize);
    void Swap(DynamicArray<T>& other) noexcept;

    T& operator[](int index);
    const T& operator[](int index) const;

    T* begin() noexcept { return data_.get(); }
    T* end() noexcept { return begin() + size_; }
    const T* begin() const noexcept { return data_.get(); }
    const T* end() const noexcept { return begin() + size_; }

    class Enumerator : public IEnumerator<T> {
    private:
        const DynamicArray<T>* array_;
        int index_;

    public:
        Enumerator(const DynamicArray<T>* array);
        bool MoveNext() override;
        const T& GetCurrent() const override;
        void Reset() override;
    };

    IEnumerator<T>* GetEnumerator() const;
};

#include "DynamicArray.tpp"
