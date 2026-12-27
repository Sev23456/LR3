#pragma once

#include "IGraph.h"
#include "DynamicArray.h"

#include <cstddef>

struct ComponentsResult {
    DynamicArray<std::size_t> components;
    std::size_t component_count = 0;
};

struct ColoringResult {
    DynamicArray<std::size_t> colors;
    std::size_t color_count = 0;
};

class GraphAlgorithms {
private:
    static constexpr std::size_t unvisited = 0;

    template <class T>
    static ColoringResult color_in_order(const IGraph<T>& graph,
                                        const DynamicArray<std::size_t>& order);

public:
    template <class T>
    static ComponentsResult bfs_components(const IGraph<T>& graph);

    template <class T>
    static ComponentsResult dfs_components(const IGraph<T>& graph);

    template <class T>
    static ColoringResult greedy_coloring(const IGraph<T>& graph);

    template <class T>
    static ColoringResult largest_first_coloring(const IGraph<T>& graph);
};

#include "GraphAlgorithms.tpp"
