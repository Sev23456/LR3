#pragma once

#include <memory>
#include <stdexcept>
#include <utility>

template <typename T> DynamicArray<T>::DynamicArray() : data(nullptr), size(0) {}

template <typename T> DynamicArray<T>::DynamicArray(std::size_t initial_size) : data(nullptr), size(initial_size) {
    if (initial_size > 0) {
        data = new T[initial_size]();
    }
}

template <typename T>
DynamicArray<T>::DynamicArray(const T *items, std::size_t count) : data(nullptr), size(count) {
    if (count > 0 && items == nullptr) {
        throw std::invalid_argument("Items cannot be null");
    }

    if (size > 0) {
        std::unique_ptr<T[]> replacement(new T[size]);
        for (std::size_t index = 0; index < size; index++) {
            replacement[index] = items[index];
        }
        data = replacement.release();
    }
}

template <typename T>
DynamicArray<T>::DynamicArray(std::initializer_list<T> items) : DynamicArray(items.begin(), items.size()) {}

template <typename T>
DynamicArray<T>::DynamicArray(const DynamicArray<T>& other) requires std::is_copy_assignable_v<T> : DynamicArray(other.data, other.size) {}

template <typename T> DynamicArray<T>& DynamicArray<T>::operator=(const DynamicArray<T>& other) requires std::is_copy_assignable_v<T> {
    if (this == &other) {
        return *this;
    }

    DynamicArray replacement(other);
    swap(replacement);
    return *this;
}

template <typename T> DynamicArray<T>::DynamicArray(DynamicArray<T>&& other) noexcept
    : data(nullptr), size(0) {
    swap(other);
}

template <typename T> DynamicArray<T>& DynamicArray<T>::operator=(DynamicArray<T>&& other) noexcept {
    if (this != &other) {
        DynamicArray replacement(std::move(other));
        swap(replacement);
    }
    return *this;
}

template <typename T> void DynamicArray<T>::swap(DynamicArray<T>& other) noexcept {
    std::swap(data, other.data);
    std::swap(size, other.size);
}

template <typename T> DynamicArray<T>::~DynamicArray() {
    delete[] data;
}

template <typename T> T& DynamicArray<T>::operator[](std::size_t index) {
    if (index >= size) {
        throw std::out_of_range("Index out of range");
    }
    return data[index];
}

template <typename T> const T& DynamicArray<T>::operator[](std::size_t index) const {
    if (index >= size) {
        throw std::out_of_range("Index out of range");
    }
    return data[index];
}

template <typename T> void DynamicArray<T>::set(std::size_t index, const T &value) {
    if (index >= size) {
        throw std::out_of_range("Index out of range");
    }

    data[index] = value;
}

template <typename T> void DynamicArray<T>::resize(std::size_t new_size) {
    if (new_size == size) {
        return;
    }

    DynamicArray replacement(new_size);
    for (std::size_t index = 0; index < size && index < new_size; index++) {
        if constexpr (std::is_nothrow_move_assignable_v<T> || !std::is_copy_assignable_v<T>) {
            replacement.data[index] = std::move(data[index]);
        } else {
            replacement.data[index] = data[index];
        }
    }

    swap(replacement);
}

template <typename T> std::size_t DynamicArray<T>::get_size() const {
    return size;
}

