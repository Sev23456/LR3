#pragma once

#include <stdexcept>
#include <limits>

template <typename T> ArraySequence<T>::ArraySequence() : items(), count(0) {}

template <typename T> ArraySequence<T>::ArraySequence(const T *items, std::size_t count)
    : items(items, count), count(count) {}

template <typename T> ArraySequence<T>::ArraySequence(ArraySequence<T> &other)
    : items(other.items), count(other.count) {}

template <typename T> ArraySequence<T>::ArraySequence(const ArraySequence<T> &other)
    : items(other.items), count(other.count) {}

template <typename T> const T& ArraySequence<T>::get_first() const {
    if (count == 0) {
        throw std::out_of_range("Sequence is empty");
    }
    return items[0];
}

template <typename T> const T& ArraySequence<T>::get_last() const {
    if (count == 0) {
        throw std::out_of_range("Sequence is empty");
    }
    return items[count - 1];
}

template <typename T> const T& ArraySequence<T>::get(std::size_t index) const {
    if (index >= count) {
        throw std::out_of_range("Index out of range");
    }
    return items[index];
}

template <typename T> Option<T> ArraySequence<T>::try_get_first() const {
    if (count == 0) {
        return Option<T>();
    }
    return Option<T>(items[0]);
}

template <typename T> Option<T> ArraySequence<T>::try_get_last() const {
    if (count == 0) {
        return Option<T>();
    }
    return Option<T>(items[count - 1]);
}

template <typename T> Option<T> ArraySequence<T>::try_get(std::size_t index) const {
    if (index >= count) {
        return Option<T>();
    }
    return Option<T>(items[index]);
}

template <typename T> std::size_t ArraySequence<T>::get_length() const {
    return count;
}

template <typename T> Sequence<T> *ArraySequence<T>::append(const T& item) {
    ArraySequence<T> *result = Instance();
    result->append_to_current(item);
    return result;
}

template <typename T> Sequence<T> *ArraySequence<T>::prepend(const T& item) {
    ArraySequence<T> *result = Instance();
    const std::size_t old_length = result->count;

    result->reallocate(old_length + 1);
    for (std::size_t index = old_length; index > 0; index--) {
        result->items.set(index, result->items[index - 1]);
    }
    result->items.set(0, item);
    result->count = old_length + 1;
    return result;
}

template <typename T> Sequence<T> *ArraySequence<T>::insert(const T& item, std::size_t index) {
    ArraySequence<T> *result = Instance();
    const std::size_t old_length = result->count;
    if (index > old_length) {
        throw std::out_of_range("Index out of range");
    }

    result->reallocate(old_length + 1);
    for (std::size_t current_index = old_length; current_index > index; current_index--) {
        result->items.set(current_index, result->items[current_index - 1]);
    }
    result->items.set(index, item);
    result->count = old_length + 1;
    return result;
}

template <typename T> Sequence<T> *ArraySequence<T>::remove(std::size_t index) {
    ArraySequence<T> *result = Instance();
    const std::size_t old_length = result->count;
    if (index >= old_length) {
        throw std::out_of_range("Index out of range");
    }

    for (std::size_t current_index = index; current_index < old_length - 1; current_index++) {
        result->items.set(current_index, result->items[current_index + 1]);
    }
    result->count = old_length - 1;
    return result;
}

template <typename T> void ArraySequence<T>::append_to_current(const T &item) {
    const std::size_t old_length = count;
    reallocate(old_length + 1);
    items.set(old_length, item);
    count = old_length + 1;
}

template <typename T> void ArraySequence<T>::reserve(std::size_t capacity) {
    if (capacity > items.get_size()) {
        items.resize(capacity);
    }
}

template <typename T> void ArraySequence<T>::reallocate(std::size_t required) {
    if (required <= items.get_size()) {
        return;
    }

    std::size_t new_capacity = items.get_size();
    if (new_capacity == 0) {
        new_capacity = 1;
    }

    while (new_capacity < required) {
        if (new_capacity > std::numeric_limits<std::size_t>::max() / 2) {
            new_capacity = required;
        } else {
            new_capacity *= 2;
        }
    }

    items.resize(new_capacity);
}
