#pragma once

#include "Sequence.h"
#include "DynamicArray.h"
#include "IEnumerator.h"
#include <stdexcept>
#include <cstddef>
#include <utility>

template <typename T> class ArraySequence : public Sequence<T> {
    protected:
        DynamicArray<T> items;
        std::size_t count;

        virtual ArraySequence<T> *Instance() override = 0;
        virtual ArraySequence<T> *Clone() const override = 0;
        virtual ArraySequence<T> *EmptyClone() const override = 0;

        void append_to_current(const T &item) override;
        void reserve(std::size_t capacity) override;
        void reallocate(std::size_t required);

    public:
        ArraySequence();
        ArraySequence(const T *items, std::size_t count);
        ArraySequence(ArraySequence<T> &other);
        ArraySequence(const ArraySequence<T> &other);
        ArraySequence<T>& operator=(const ArraySequence<T>& other) = default;

        const T& get_first() const override;
        const T& get_last() const override;
        const T& get(std::size_t index) const override;

        Option<T> try_get_first() const override;
        Option<T> try_get_last() const override;
        Option<T> try_get(std::size_t index) const override;

        std::size_t get_length() const override;

        Sequence<T> *append(const T& item) override;
        Sequence<T> *prepend(const T& item) override;
        Sequence<T> *insert(const T& item, std::size_t index) override;
        Sequence<T> *remove(std::size_t index) override;

        class Enumerator : public IEnumerator<T> {
        private:
            const DynamicArray<T>& sequence;
            std::size_t next_index = 0;
            std::size_t count;
            bool positioned = false;

        public:
            Enumerator(const DynamicArray<T>& array, std::size_t count)
                : sequence(array), count(count) {}

            bool move_next() override {
                positioned = next_index < count;
                if (positioned) {
                    ++next_index;
                }
                return positioned;
            }

            const T& get_curr() const override {
                if (!positioned) {
                    throw std::out_of_range("Enumerator is not positioned on an element");
                }
                return sequence[next_index - 1];
            }

            bool reset() override {
                next_index = 0;
                positioned = false;
                return true;
            }
        };

        IEnumerator<T> *get_enumerator() const override {
            return new Enumerator(items, count);
        }
};

template <typename T> class MutableArraySequence : public ArraySequence<T> {
    protected:
        ArraySequence<T> *Instance() override {
            return this;
        }

        ArraySequence<T> *Clone() const override {
            return new MutableArraySequence<T>(*this);
        }

        ArraySequence<T> *EmptyClone() const override {
            return new MutableArraySequence<T>();
        }

    public:
        MutableArraySequence() : ArraySequence<T>() {};
        MutableArraySequence(const T *items, std::size_t count) : ArraySequence<T>(items, count) {};
        MutableArraySequence(const ArraySequence<T> &other) : ArraySequence<T>(other) {}

        void set(std::size_t index, const T& value) {
            if (index >= this->count) {
                throw std::out_of_range("Index out of range");
            }
            this->items.set(index, value);
        }

        void swap(MutableArraySequence<T>& other) noexcept {
            this->items.swap(other.items);
            std::swap(this->count, other.count);
        }
};

template <typename T> class ImmutableArraySequence : public ArraySequence<T> {
    protected:
        ArraySequence<T> *Instance() override {
            return Clone();
        }

        ArraySequence<T> *Clone() const override {
            return new ImmutableArraySequence<T>(*this);
        }

        ArraySequence<T> *EmptyClone() const override {
            return new ImmutableArraySequence<T>();
        }

    public:
        ImmutableArraySequence() : ArraySequence<T>() {};
        ImmutableArraySequence(const T *items, std::size_t count) : ArraySequence<T>(items, count) {};
        ImmutableArraySequence(const ArraySequence<T> &other) : ArraySequence<T>(other) {};
};

#include "ArraySequence.tpp"
