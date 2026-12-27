#pragma once

#include "Graph_Matrix.h"

// Унициццировать имена переменных

#include <stdexcept>

template <class T>
void MatrixGraph<T>::validate_vertex(std::size_t index) const {
    if (!contains_vertex(index)) {
        throw std::out_of_range("Invalid vertex index");
    }
}

template <class T>
bool MatrixGraph<T>::contains_vertex(std::size_t index) const {
    return index < vertex_count();
}

template <class T>
std::size_t MatrixGraph<T>::add_vertex(const T& value) {
    std::size_t index = vertex_count();

    DynamicArray<T> vertices(index + 1);
    DynamicArray<std::size_t> degrees(index + 1);

    for (std::size_t i = 0; i < index; i++) {
        vertices[i] = vertices_[i];
        degrees[i] = degrees_[i];
    }

    vertices[index] = value;

    adjacency_.resize(index + 1, index + 1);

    vertices_.swap(vertices);
    degrees_.swap(degrees);

    return index;
}

template <class T>
bool MatrixGraph<T>::remove_vertex(std::size_t index) {
    if (!contains_vertex(index)) {
        return false;
    }

    std::size_t last = vertex_count() - 1;
    std::size_t removed_degree = degrees_[index];

    DynamicArray<T> vertices(last);
    DynamicArray<std::size_t> degrees(last);

    for (std::size_t i = 0; i < last; i++) {
        std::size_t source = (i == index) ? last : i;

        vertices[i] = vertices_[source];
        degrees[i] = degrees_[source];

        if (adjacency_.get_el(source, index)) {
            --degrees[i];
        }
    }

    if (index != last) {
        adjacency_.swap_rows(index, last);
        adjacency_.swap_columns(index, last);
    }

    try {
        adjacency_.resize(last, last);
    } catch (...) {
        if (index != last) {
            adjacency_.swap_rows(index, last);
            adjacency_.swap_columns(index, last);
        }
        throw;
    }
    
    vertices_.swap(vertices);
    degrees_.swap(degrees);

    edge_count_ -= removed_degree;

    return true;
}

template <class T>
bool MatrixGraph<T>::add_edge(std::size_t u, std::size_t v) {
    if (!contains_vertex(u) || !contains_vertex(v) || u == v || contains_edge(u, v)) {
        return false;
    }

    adjacency_.set_el(u, v, true);
    adjacency_.set_el(v, u, true);

    degrees_[u]++;
    degrees_[v]++;
    edge_count_++;

    return true;
}

template <class T>
bool MatrixGraph<T>::remove_edge(std::size_t u, std::size_t v) {
    if (!contains_edge(u, v)) {
        return false;
    }

    adjacency_.set_el(u, v, false);
    adjacency_.set_el(v, u, false);

    degrees_[u]--;
    degrees_[v]--;
    edge_count_--;

    return true;
}

template <class T>
bool MatrixGraph<T>::contains_edge(std::size_t u, std::size_t v) const {
    return contains_vertex(u) &&
           contains_vertex(v) &&
           adjacency_.get_el(u, v); 
}

template <class T>
const T& MatrixGraph<T>::get_value(std::size_t index) const {
    validate_vertex(index);
    return vertices_[index];
}

template <class T>
void MatrixGraph<T>::set_value(std::size_t index, const T& value) {
    validate_vertex(index);
    vertices_[index] = value;
}

template <class T>
void MatrixGraph<T>::visit_neighbors(std::size_t index, 
    const std::function<void(std::size_t)>& visit) const {
        validate_vertex(index);

        for  (std::size_t i = 0; i < vertex_count(); i++) {
            if (adjacency_.get_el(index, i)) {
                visit(i);
            }
        }
}

template <class T>
std::size_t MatrixGraph<T>::degree(std::size_t index) const {
    validate_vertex(index);
    return degrees_[index];
}

template <class T>
std::size_t MatrixGraph<T>::vertex_count() const {
    return vertices_.get_size();
}

template <class T>
std::size_t MatrixGraph<T>::edge_count() const {
    return edge_count_;
}

template <class T>
bool MatrixGraph<T>::is_empty() const {
    return vertex_count() == 0;
}

template <class T>
void MatrixGraph<T>::clear() {
    adjacency_.resize(0, 0);
    vertices_.resize(0);
    degrees_.resize(0);
    edge_count_=0;
}
