#pragma once

#include "DynamicArray.h"
#include "Matrix.h"
#include "IGraph.h"

#include <cstddef>
#include <functional>

template <class T>
class MatrixGraph : public IGraph<T> {
private:
    DynamicArray<T> vertices_; // массив вершин
    MutableMatrix<bool> adjacency_; // матрица смежности
    DynamicArray<std::size_t> degrees_; // массив степеней вершин
    std::size_t edge_count_ = 0;

    void validate_vertex(std::size_t index) const; // Выносить ли в IGraph

    public:
        MatrixGraph() = default;
        ~MatrixGraph() override = default;

        std::size_t add_vertex(const T& value) override;
        bool remove_vertex(std::size_t id) override;

        bool add_edge(std::size_t u, std::size_t v) override;
        bool remove_edge(std::size_t u, std::size_t v) override;

        bool contains_vertex(std::size_t id) const override;
        bool contains_edge(std::size_t u, std::size_t v) const override;

        const T& get_value(std::size_t id) const override;
        void set_value(std::size_t id, const T& value) override;

        void visit_neighbors(std::size_t id, 
            const std::function<void(std::size_t)>& visit) const override;

        std::size_t degree(std::size_t id) const override;
        std::size_t vertex_count() const override;
        std::size_t edge_count() const override;

        bool is_empty() const override;
        void clear() override;
};

#include "Graph_Matrix.tpp"