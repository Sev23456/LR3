#pragma once

#include <algorithm>

template <class T>
ComponentsResult GraphAlgorithms::bfs_components(const IGraph<T>& graph) {
    std::size_t count = graph.vertex_count();
    ComponentsResult result{DynamicArray<std::size_t>(count), 0};
    DynamicArray<std::size_t> queue(count);

    for (std::size_t start = 0; start < count; start++) {
        if (result.components[start] != unvisited) {
            continue;
        }

        std::size_t head = 0;
        std::size_t tail = 0;

        result.component_count++;
        result.components[start] = result.component_count;
        queue[tail++] = start; // Добавляем узел в очередь

        while (head < tail) {
            std::size_t current = queue[head++];

            graph.visit_neighbors(current, [&](std::size_t neighbor) {
                if (result.components[neighbor] == unvisited) {
                    result.components[neighbor] = result.component_count;
                    queue[tail++] = neighbor;
                }
            });
        }

    }

    return result;
}

template <class T>
ComponentsResult GraphAlgorithms::dfs_components(const IGraph<T>& graph) {
    std::size_t count = graph.vertex_count();
    ComponentsResult result{DynamicArray<std::size_t>(count), 0};
    DynamicArray<std::size_t> stack(count);

    for (std::size_t start = 0; start < count; start++) {
        if (result.components[start] != unvisited) {
            continue;
        }

        std::size_t top = 0;

        result.component_count++;
        result.components[start] = result.component_count;
        stack[top++] = start;

        while (top > 0) {
            std::size_t current = stack[--top];

            graph.visit_neighbors(current, [&](std::size_t neighbor) {
                if (result.components[neighbor] == unvisited) {
                    result.components[neighbor] = result.component_count;
                    stack[top++] = neighbor;
                }
            });
        }

    }

    return result;
}

template <class T>
ColoringResult GraphAlgorithms::color_in_order(const IGraph<T>& graph,
                                               const DynamicArray<std::size_t>& order) {
    std::size_t count = graph.vertex_count();
    ColoringResult result{DynamicArray<std::size_t>(count), 0};
    DynamicArray<std::size_t> marks(count);

    for (std::size_t i = 0; i < count; i++) {
        std::size_t current = order[i];
        std::size_t stamp = i + 1;

        graph.visit_neighbors(current, [&](std::size_t neighbor) {
            std::size_t color = result.colors[neighbor];
            if (color != 0) {
                marks[color - 1] = stamp;
            }
        });

        std::size_t color = 1;
        while (marks[color - 1] == stamp) {
            color++;
        }

        result.colors[current] = color;
        if (color > result.color_count) {
            result.color_count = color;
        }
    }

    return result;
}

template <class T>
ColoringResult GraphAlgorithms::greedy_coloring(const IGraph<T>& graph) {
    std::size_t count = graph.vertex_count();
    DynamicArray<std::size_t> order(count);
    for (std::size_t i = 0; i < count; i++) {
        order[i] = i;
    }
    return color_in_order(graph, order);
}

template <class T>
ColoringResult GraphAlgorithms::largest_first_coloring(const IGraph<T>& graph) {
    std::size_t count = graph.vertex_count();
    DynamicArray<std::size_t> order(count);
    for (std::size_t i = 0; i < count; i++) {
        order[i] = i;
    }

    if (count > 1) {
        std::sort(&order[0], &order[0] + count, [&](std::size_t u, std::size_t v) {
            std::size_t first_degree = graph.degree(u);
            std::size_t second_degree = graph.degree(v);
            return first_degree == second_degree ? u < v : first_degree > second_degree;
        });
    }

    return color_in_order(graph, order);
}
