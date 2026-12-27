#pragma once

#include "IGraph.h"
#include "DynamicArray.h"
#include "BinarySearchTree.h"

template <class T>
class ListGraph : public IGraph<T> {
private:
    struct Vertex {
        T value;
        BinarySearchTree<std::size_t> neighbors;
    };

    DynamicArray<Vertex> vertices_;
    std::size_t edge_count_ = 0;

    void validate_vertex(std::size_t index) const;

public:
    ListGraph() = default;
    ~ListGraph() override = default;

    std::size_t add_vertex(const T& value) override;
    bool remove_vertex(std::size_t index) override;

    bool add_edge(std::size_t u, std::size_t v) override;
    bool remove_edge(std::size_t u, std::size_t v) override;

    bool contains_vertex(std::size_t index) const override;
    bool contains_edge(std::size_t u, std::size_t v) const override;

    const T& get_value(std::size_t id) const override;
    void set_value(std::size_t index, const T& value) override;

    void visit_neighbors(std::size_t index, 
        const std::function<void(std::size_t)>& visit) const override;

    std::size_t degree(std::size_t index) const override;
    std::size_t vertex_count() const override;
    std::size_t edge_count() const override;

    bool is_empty() const override;
    void clear() override;
};

#include "Graph_List.tpp"