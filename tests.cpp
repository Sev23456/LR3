#include "Graph_Matrix.h"
#include "GraphAlgorithms.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifdef NDEBUG
#error "Compile tests without NDEBUG to keep assertions enabled."
#endif

using ReferenceMatrix = std::vector<std::vector<bool>>;

std::vector<std::size_t> reference_components(ReferenceMatrix reachable) {
    std::size_t count = reachable.size();
    for (std::size_t i = 0; i < count; i++) {
        reachable[i][i] = true;
    }

    // Independent transitive-closure algorithm used only as a test oracle.
    for (std::size_t k = 0; k < count; k++) {
        for (std::size_t u = 0; u < count; u++) {
            for (std::size_t v = 0; v < count; v++) {
                reachable[u][v] = reachable[u][v] ||
                    (reachable[u][k] && reachable[k][v]);
            }
        }
    }

    std::vector<std::size_t> components(count, 0);
    std::size_t next = 0;
    for (std::size_t u = 0; u < count; u++) {
        if (components[u] != 0) {
            continue;
        }
        next++;
        for (std::size_t v = 0; v < count; v++) {
            if (reachable[u][v]) {
                components[v] = next;
            }
        }
    }
    return components;
}

void check_coloring(const ColoringResult& result, const ReferenceMatrix& edges,
                    bool largest_first) {
    std::size_t count = edges.size();
    assert(result.colors.get_size() == count);
    std::vector<std::size_t> order(count);
    for (std::size_t i = 0; i < count; i++) {
        order[i] = i;
    }
    if (largest_first) {
        std::stable_sort(order.begin(), order.end(), [&](std::size_t u, std::size_t v) {
            return std::count(edges[u].begin(), edges[u].end(), true) >
                   std::count(edges[v].begin(), edges[v].end(), true);
        });
    }

    std::vector<std::size_t> expected(count, 0);
    std::size_t colors = 0;
    for (std::size_t u : order) {
        std::vector<bool> used(count + 1, false);
        for (std::size_t v = 0; v < count; v++) {
            if (edges[u][v]) {
                used[expected[v]] = true;
                assert(result.colors[u] != result.colors[v]);
            }
        }
        std::size_t color = 1;
        while (used[color]) {
            color++;
        }
        expected[u] = color;
        assert(result.colors[u] == color);
        colors = std::max(colors, color);
    }
    assert(result.color_count == colors);
}

void check_graph(const IGraph<int>& graph, const ReferenceMatrix& edges,
                 const std::vector<int>& values) {
    std::size_t count = values.size();
    std::size_t edge_count = 0;
    assert(graph.vertex_count() == count);
    assert(graph.is_empty() == (count == 0));
    assert(!graph.contains_vertex(count));

    for (std::size_t u = 0; u < count; u++) {
        assert(graph.contains_vertex(u));
        assert(graph.get_value(u) == values[u]);
        assert(!graph.contains_edge(u, count));

        std::vector<std::size_t> expected;
        for (std::size_t v = 0; v < count; v++) {
            assert(graph.contains_edge(u, v) == edges[u][v]);
            if (edges[u][v]) {
                expected.push_back(v);
                if (u < v) {
                    edge_count++;
                }
            }
        }

        std::vector<std::size_t> actual;
        graph.visit_neighbors(u, [&](std::size_t v) {
            actual.push_back(v);
        });
        assert(actual == expected);
        assert(graph.degree(u) == expected.size());
    }

    assert(graph.edge_count() == edge_count);
    std::vector<std::size_t> expected = reference_components(edges);
    std::size_t component_count = 0;
    for (std::size_t label : expected) {
        if (label > component_count) {
            component_count = label;
        }
    }

    ComponentsResult bfs = GraphAlgorithms::bfs_components(graph);
    ComponentsResult dfs = GraphAlgorithms::dfs_components(graph);
    assert(bfs.component_count == component_count);
    assert(dfs.component_count == component_count);
    assert(bfs.components.get_size() == count);
    assert(dfs.components.get_size() == count);

    for (std::size_t i = 0; i < count; i++) {
        assert(bfs.components[i] != 0);
        assert(dfs.components[i] != 0);
        assert(bfs.components[i] == expected[i]);
        assert(dfs.components[i] == expected[i]);
    }
    check_coloring(GraphAlgorithms::greedy_coloring(graph), edges, false);
    check_coloring(GraphAlgorithms::largest_first_coloring(graph), edges, true);
}

void populate_graph(IGraph<int>& graph, const ReferenceMatrix& edges,
                    const std::vector<int>& values) {
    for (std::size_t i = 0; i < values.size(); i++) {
        std::size_t index = graph.add_vertex(values[i]);
        assert(index == i);
    }

    for (std::size_t u = 0; u < values.size(); u++) {
        for (std::size_t v = u + 1; v < values.size(); v++) {
            if (edges[u][v]) {
                bool inserted = graph.add_edge(u, v);
                assert(inserted);
            }
        }
    }
}

void remove_reference_vertex(ReferenceMatrix& edges, std::vector<int>& values,
                             std::size_t index) {
    std::size_t last = values.size() - 1;
    if (index != last) {
        std::swap(values[index], values[last]);
        std::swap(edges[index], edges[last]);

        for (std::vector<bool>& row : edges) {
            bool value = row[index];
            row[index] = row[last];
            row[last] = value;
        }
    }
    values.pop_back();
    edges.pop_back();
    for (std::vector<bool>& row : edges) {
        row.pop_back();
    }
}

void test_operations() {
    MatrixGraph<std::string> graph;
    assert(graph.is_empty());
    assert(!graph.remove_vertex(0));
    assert(!graph.add_edge(0, 0));
    assert(!graph.remove_edge(0, 0));

    assert(graph.add_vertex("A") == 0);
    assert(graph.add_vertex("B") == 1);
    assert(graph.add_edge(0, 1));
    assert(!graph.add_edge(1, 0));
    assert(!graph.add_edge(0, 0));
    assert(!graph.add_edge(0, 2));
    assert(graph.contains_edge(1, 0));
    assert(graph.degree(0) == 1 && graph.degree(1) == 1);
    assert(graph.edge_count() == 1);

    graph.set_value(1, "C");
    assert(graph.get_value(1) == "C");
    assert(graph.remove_edge(1, 0));
    assert(!graph.remove_edge(0, 1));
    assert(graph.edge_count() == 0);
    assert(graph.degree(0) == 0 && graph.degree(1) == 0);

    bool rejected = false;
    try {
        graph.degree(2);
    } catch (const std::out_of_range&) {
        rejected = true;
    }
    assert(rejected);

    graph.clear();
    assert(graph.is_empty());
    assert(graph.add_vertex("New") == 0);
    assert(graph.remove_vertex(0));
    assert(graph.is_empty());
}

int main() {
    test_operations();

    MatrixGraph<int> path;
    for (int i = 0; i < 4; i++) {
        path.add_vertex(i);
    }
    path.add_edge(0, 2);
    path.add_edge(2, 3);
    path.add_edge(3, 1);
    assert(GraphAlgorithms::greedy_coloring<int>(path).color_count == 3);
    assert(GraphAlgorithms::largest_first_coloring<int>(path).color_count == 2);

    std::size_t graph_cases = 0;
    std::size_t deletion_cases = 0;

    // Enumerate every simple undirected graph with at most five vertices.
    for (std::size_t count = 0; count <= 5; count++) {
        std::size_t edge_slots = count == 0 ? 0 : count * (count - 1) / 2;
        std::size_t total = std::size_t{1} << edge_slots;

        for (std::size_t mask = 0; mask < total; mask++) {
            ReferenceMatrix edges(count, std::vector<bool>(count, false));
            std::vector<int> values(count);
            std::size_t bit = 0;

            for (std::size_t u = 0; u < count; u++) {
                values[u] = static_cast<int>(u);
                for (std::size_t v = u + 1; v < count; v++) {
                    if ((mask >> bit) & 1u) {
                        edges[u][v] = edges[v][u] = true;
                    }
                    bit++;
                }
            }

            MatrixGraph<int> graph;
            populate_graph(graph, edges, values);
            check_graph(graph, edges, values);
            graph_cases++;

            for (std::size_t index = 0; index < count; index++) {
                MatrixGraph<int> reduced;
                populate_graph(reduced, edges, values);
                ReferenceMatrix reduced_edges = edges;
                std::vector<int> reduced_values = values;

                bool removed = reduced.remove_vertex(index);
                assert(removed);
                remove_reference_vertex(reduced_edges, reduced_values, index);
                check_graph(reduced, reduced_edges, reduced_values);
                deletion_cases++;
            }
        }
    }

    std::cout << "All tests passed.\n"
              << "Graph cases: " << graph_cases << '\n'
              << "Vertex deletion cases: " << deletion_cases << '\n';
}
