#pragma once

#include "ArraySequence.h"

#include <cmath>
#include <cstddef>
#include <complex>
#include <stdexcept>

template <typename T> class Matrix {
    protected:
        MutableArraySequence<T> items;
        std::size_t rows;
        std::size_t columns;

        virtual Matrix<T> *Instance() = 0;
        virtual Matrix<T> *Clone() const = 0;
        virtual Matrix<T> *Empty() const = 0;

        static std::size_t checked_size(std::size_t rows, std::size_t columns);
        std::size_t index_transform(std::size_t row, std::size_t column) const;
        void append_to_current(const T &value);
        void set_to_current(std::size_t row, std::size_t column, const T &value);

    public:
        Matrix();
        Matrix(const T *items, std::size_t size);
        Matrix(const T *items, std::size_t row_count, std::size_t column_count);
        Matrix(const Matrix<T> &other);
        virtual ~Matrix() = default;

        std::size_t get_rows() const;
        std::size_t get_columns() const;
        const T &get_el(std::size_t row, std::size_t column) const;
        Matrix<T> *set_el(std::size_t row, std::size_t column, const T &value);
        Matrix<T>* resize(std::size_t new_rows, std::size_t new_columns);

        Matrix<T> *sum(const Matrix<T> &other);
        Matrix<T> *scalar_product(const T &scalar);
        Matrix<T> *matrix_product(const Matrix<T> &other);

        double count_norm() const;

        Matrix<T> *operator+=(const Matrix<T> &other);
        Matrix<T> *operator*=(const T &scalar);
        Matrix<T> *operator*=(const Matrix<T> &other);

        Matrix<T> *operator+(const Matrix<T> &other);
        Matrix<T> *operator*(const T &scalar);
        Matrix<T> *operator*(const Matrix<T> &other);

        Matrix<T> *swap_rows(std::size_t first, std::size_t second);
        Matrix<T> *multiply_row(std::size_t row, const T &scalar);
        Matrix<T> *add_row(std::size_t target, std::size_t source, const T &scalar);

        Matrix<T> *swap_columns(std::size_t first, std::size_t second);
        Matrix<T> *multiply_column(std::size_t column, const T &scalar);
        Matrix<T> *add_column(std::size_t target, std::size_t source, const T &scalar);
};

template <typename T> class MutableMatrix : public Matrix<T> {
    protected:
        Matrix<T> *Instance() override {
            return this;
        }

        Matrix<T> *Clone() const override {
            return new MutableMatrix<T>(*this);
        }

        Matrix<T> *Empty() const override {
            return new MutableMatrix<T>();
        }

    public:
        MutableMatrix() : Matrix<T>() {};
        MutableMatrix(const T *items, std::size_t size) : Matrix<T>(items, size) {};
        MutableMatrix(const T *items, std::size_t rows, std::size_t columns) : Matrix<T>(items, rows, columns) {};
        MutableMatrix(const Matrix<T> &other) : Matrix<T>(other) {};
};

template <typename T> class ImmutableMatrix : public Matrix<T> {
    protected:
        Matrix<T> *Instance() override {
            return Clone();
        }

        Matrix<T> *Clone() const override {
            return new ImmutableMatrix<T>(*this);
        }

        Matrix<T> *Empty() const override {
            return new ImmutableMatrix<T>();
        }

    public:
        ImmutableMatrix() : Matrix<T>() {};
        ImmutableMatrix(const T *items, std::size_t size) : Matrix<T>(items, size) {};
        ImmutableMatrix(const T *items, std::size_t rows, std::size_t columns) : Matrix<T>(items, rows, columns) {};
        ImmutableMatrix(const Matrix<T> &other) : Matrix<T>(other) {};
};

#include "Matrix.tpp"
