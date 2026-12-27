#include "Matrix.h"
#include <limits>
#include <memory>

template <typename T> Matrix<T>::Matrix()
    : items(), rows(0), columns(0) {}

template <typename T> Matrix<T>::Matrix(const T *source, std::size_t size)
    : items(), rows(size), columns(size) {
    std::size_t count = checked_size(size, size);
    if (count > 0 && source == nullptr) {
        throw std::invalid_argument("Items cannot be null");
    }

    for (std::size_t index = 0; index < count; index++) {
        append_to_current(source[index]);
    }
}

template <typename T> Matrix<T>::Matrix(const T *source, std::size_t row_count, std::size_t column_count)
    : items(), rows(row_count), columns(column_count) {
    std::size_t count = checked_size(row_count, column_count);
    if (count > 0 && source == nullptr) {
        throw std::invalid_argument("Items cannot be null");
    }

    for (std::size_t index = 0; index < count; index++) {
        append_to_current(source[index]);
    }
}

template <typename T> Matrix<T>::Matrix(const Matrix<T> &other)
    : items(other.items), rows(other.rows), columns(other.columns) {}

template <typename T> std::size_t Matrix<T>::get_rows() const {
    return rows;
}

template <typename T> std::size_t Matrix<T>::get_columns() const {
    return columns;
}

template <typename T> std::size_t Matrix<T>::checked_size(std::size_t rows, std::size_t columns) {
    if (columns != 0 && rows > std::numeric_limits<std::size_t>::max() / columns) {
        throw std::length_error("Matrix is too large");
    }
    return rows * columns;
}

template <typename T> std::size_t Matrix<T>::index_transform(std::size_t row, std::size_t column) const {
    return row * columns + column;
}

template <typename T> void Matrix<T>::append_to_current(const T &value) {
    items.append(value);
}

template <typename T> void Matrix<T>::set_to_current(std::size_t row, std::size_t column, const T &value) {
    std::size_t real_index = index_transform(row, column);
    items.set(real_index, value);
}

template <typename T> const T &Matrix<T>::get_el(std::size_t row, std::size_t column) const {
    if (row >= rows) {
        throw std::out_of_range("Row index out of range");
    }
    if (column >= columns) {
        throw std::out_of_range("Column index out of range");
    }

    return items.get(index_transform(row, column));
}

template <typename T> Matrix<T> *Matrix<T>::set_el(std::size_t row, std::size_t column, const T &value) {
    if (row >= rows) {
        throw std::out_of_range("Row index out of range");
    }
    if (column >= columns) {
        throw std::out_of_range("Column index out of range");
    }

    Matrix<T> *result = Instance();
    result->set_to_current(row, column, value);
    return result;
}

template <typename T> Matrix<T>* Matrix<T>::resize(std::size_t new_rows, std::size_t new_columns) {
    checked_size(new_rows, new_columns);
    MutableArraySequence<T> replacement;

    for (std::size_t row = 0; row < new_rows; ++row) {
        for (std::size_t column = 0; column < new_columns; ++column) {
            if (row < rows && column < columns) {
                replacement.append(get_el(row, column));
            } else {
                replacement.append(T{});
            }
        }
    }

    Matrix<T>* result = Instance();
    result->items.swap(replacement);
    result->rows = new_rows;
    result->columns = new_columns;
    return result;
}

template <typename T> Matrix<T> *Matrix<T>::sum(const Matrix<T> &other) {
    if (rows != other.rows || columns != other.columns) {
        throw std::out_of_range("Matrices have different sizes");
    }

    Matrix<T> *result = Instance();

    for (std::size_t row = 0; row < rows; row++) {
        for (std::size_t column = 0; column < columns; column++) {
            T value = result->get_el(row, column) + other.get_el(row, column);
            result->set_to_current(row, column, value);
        }
    }

    return result;
}

template <typename T> Matrix<T> *Matrix<T>::scalar_product(const T &scalar) {
    Matrix<T> *result = Instance();

    for (std::size_t row = 0; row < rows; row++) {
        for (std::size_t column = 0; column < columns; column++) {
            T value = result->get_el(row, column) * scalar;
            result->set_to_current(row, column, value);
        }
    }

    return result;
}

template <typename T> Matrix<T> *Matrix<T>::matrix_product(const Matrix<T> &other) {
    if (columns != other.rows) {
        throw std::out_of_range("Matrices have incompatible sizes");
    }

    checked_size(rows, other.columns);
    Matrix<T> *result = Empty();
    result->rows = rows;
    result->columns = other.columns;

    for (std::size_t row = 0; row < rows; row++) {
        for (std::size_t column = 0; column < other.columns; column++) {
            T value{};

            for (std::size_t k = 0; k < columns; k++) {
                value += get_el(row, k) * other.get_el(k, column);
            }

            result->append_to_current(value);
        }
    }

    return result;
}

template <typename T> double Matrix<T>::count_norm() const {
    double result = 0;

    for (std::size_t index = 0; index < rows * columns; index++) {
        double value = std::abs(items.get(index));
        result += value * value;
    }

    return std::sqrt(result);
}

template <typename T> Matrix<T> *Matrix<T>::operator+=(const Matrix<T> &other) {
    return sum(other);
}

template <typename T> Matrix<T> *Matrix<T>::operator*=(const T &scalar) {
    return scalar_product(scalar);
}

template <typename T> Matrix<T> *Matrix<T>::operator*=(const Matrix<T> &other) {
    Matrix<T> *result = Instance();
    Matrix<T> *product = result->matrix_product(other);

    result->items = product->items;
    result->rows = product->rows;
    result->columns = product->columns;

    delete product;
    return result;
}

template <typename T> Matrix<T> *Matrix<T>::operator+(const Matrix<T> &other) {
    Matrix<T> *result = Clone();
    Matrix<T> *updated = (*result += other);
    if (updated != result) {
        delete result;
    }
    return updated;
}

template <typename T> Matrix<T> *Matrix<T>::operator*(const T &scalar) {
    Matrix<T> *result = Clone();
    Matrix<T> *updated = (*result *= scalar);
    if (updated != result) {
        delete result;
    }
    return updated;
}

template <typename T> Matrix<T> *Matrix<T>::operator*(const Matrix<T> &other) {
    Matrix<T> *result = Clone();
    Matrix<T> *updated = (*result *= other);
    if (updated != result) {
        delete result;
    }
    return updated;
}

template <typename T> Matrix<T> *Matrix<T>::swap_rows(std::size_t first, std::size_t second) {
    if (first >= rows || second >= rows) {
        throw std::out_of_range("Row index out of range");
    }

    Matrix<T> *result = Instance();

    for (std::size_t column = 0; column < columns; column++) {
        T first_value = result->get_el(first, column);
        T second_value = result->get_el(second, column);

        result->set_to_current(first, column, second_value);
        result->set_to_current(second, column, first_value);
    }

    return result;
}

template <typename T> Matrix<T> *Matrix<T>::multiply_row(std::size_t row, const T &scalar) {
    if (row >= rows) {
        throw std::out_of_range("Row index out of range");
    }

    Matrix<T> *result = Instance();

    for (std::size_t column = 0; column < columns; column++) {
        T value = result->get_el(row, column) * scalar;
        result->set_to_current(row, column, value);
    }

    return result;
}

template <typename T> Matrix<T> *Matrix<T>::add_row(std::size_t target, std::size_t source, const T &scalar) {
    if (target >= rows || source >= rows) {
        throw std::out_of_range("Row index out of range");
    }

    Matrix<T> *result = Instance();

    for (std::size_t column = 0; column < columns; column++) {
        T value = result->get_el(target, column) + scalar * result->get_el(source, column);
        result->set_to_current(target, column, value);
    }

    return result;
}

template <typename T> Matrix<T> *Matrix<T>::swap_columns(std::size_t first, std::size_t second) {
    if (first >= columns || second >= columns) {
        throw std::out_of_range("Column index out of range");
    }

    Matrix<T> *result = Instance();

    for (std::size_t row = 0; row < rows; row++) {
        T first_value = result->get_el(row, first);
        T second_value = result->get_el(row, second);

        result->set_to_current(row, first, second_value);
        result->set_to_current(row, second, first_value);
    }

    return result;
}

template <typename T> Matrix<T> *Matrix<T>::multiply_column(std::size_t column, const T &scalar) {
    if (column >= columns) {
        throw std::out_of_range("Column index out of range");
    }

    Matrix<T> *result = Instance();

    for (std::size_t row = 0; row < rows; row++) {
        T value = result->get_el(row, column) * scalar;
        result->set_to_current(row, column, value);
    }

    return result;
}

template <typename T> Matrix<T> *Matrix<T>::add_column(std::size_t target, std::size_t source, const T &scalar) {
    if (target >= columns || source >= columns) {
        throw std::out_of_range("Column index out of range");
    }

    Matrix<T> *result = Instance();

    for (std::size_t row = 0; row < rows; row++) {
        T value = result->get_el(row, target) + scalar * result->get_el(row, source);
        result->set_to_current(row, target, value);
    }

    return result;
}
