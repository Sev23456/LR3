#pragma once

#include <cstddef>
#include <initializer_list>
#include <type_traits>

template <typename T>
class DynamicArray {
private:
    T* data;
    std::size_t size;
public:

    DynamicArray();
    DynamicArray(const T *items, std::size_t count);
    DynamicArray(std::initializer_list<T> items);
    explicit DynamicArray(std::size_t initial_size);
    DynamicArray(const DynamicArray<T>& other) requires std::is_copy_assignable_v<T>;
    DynamicArray<T>& operator=(const DynamicArray<T>& other) requires std::is_copy_assignable_v<T>;
    DynamicArray(DynamicArray<T>&& other) noexcept;
    DynamicArray<T>& operator=(DynamicArray<T>&& other) noexcept;
    void swap(DynamicArray<T>& other) noexcept;

    ~DynamicArray();

    T& operator[](std::size_t index);
    const T& operator[](std::size_t index) const;

    std::size_t get_size() const;

    void set(std::size_t index, const T &value);
    void resize(std::size_t new_size);

};

#include "DynamicArray.tpp"
