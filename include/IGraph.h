#pragma once

#include <cstddef>
#include <functional>

template <class T>
class IGraph {
public:
    virtual ~IGraph() = default;

    virtual std::size_t add_vertex(const T& value) = 0;
    virtual bool remove_vertex(std::size_t index) = 0;

    virtual bool add_edge(std::size_t u, std::size_t v) = 0;
    virtual bool remove_edge(std::size_t u, std::size_t v) = 0;

    virtual const T& get_value(std::size_t index) const = 0;
    virtual void set_value(std::size_t index, const T& value) = 0;

    virtual void visit_neighbors(std::size_t index, 
            const std::function<void(std::size_t)>& visit) const = 0;

    virtual std::size_t degree(std::size_t index) const = 0;
    virtual std::size_t vertex_count() const = 0;

    virtual bool is_empty() const = 0;
    virtual void clear() = 0;

    virtual bool contains_vertex(std::size_t index) const = 0;
    virtual bool contains_edge(std::size_t u, std::size_t v) const = 0;
    virtual std::size_t edge_count() const = 0;
};