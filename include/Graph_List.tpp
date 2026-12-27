#pragma once
#include "Graph_List.h"
#include <stdexcept>

template <class T>
void ListGraph<T>::validate_vertex(std::size_t index) const {
    if (!contains_vertex(index)) {
        throw std::out_of_range("Invalid vertex index");
    }
}

template <class T>
std::size_t ListGraph<T>::add_vertex(const T& value) {
    std::size_t index = vertex_count();

    DynamicArray<Vertex> vertices(index + 1);

    for (std::size_t i = 0; i < index; i++) {
        vertices[i].value = vertices_[i].value;
    }

    vertices[index].value = value;

    for (std::size_t i = 0; i < index; i++) {
        vertices[i].neighbors.swap(vertices_[i].neighbors);
    }

    vertices_.swap(vertices);

    return index;
}

template <class T>
bool ListGraph<T>::remove_vertex(std::size_t index) {
    if (!contains_vertex(index)) {
        return false;
    }

    std::size_t last = vertex_count() - 1;

    DynamicArray<std::size_t> removed(degree(index));
    std::size_t position = 0;

    try {
        for (std::size_t i = 0; i < moved.get_size(); i++) {
            std::size_t neighbor = moved[i];

            if (neighbor != index && vertices_[neighbor].neighbors.insert(index)) {
                vertices_[neighbor].neighbors.insert
            }
        }
    }
}