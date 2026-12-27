#include "Graph_Matrix.h"
#include "GraphAlgorithms.h"

#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <numbers>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

struct Point {
    int x;
    int y;
};

bool read_size(const char* prompt, std::size_t& value) {
    std::string line;
    while (std::cout << prompt && std::getline(std::cin, line)) {
        std::istringstream input(line);
        input >> std::ws;
        if (input.peek() != '-' && input >> value &&
            (input >> std::ws).eof()) {
            return true;
        }
        std::cout << "Enter a non-negative integer.\n";
    }
    return false;
}

void draw_graph(const IGraph<std::string>& graph) {
    constexpr int width = 73;
    constexpr int height = 21;
    std::size_t count = graph.vertex_count();
    if (count == 0 || count > 16) {
        return;
    }

    std::array<std::string, height> canvas;
    for (std::string& row : canvas) {
        row.assign(width, ' ');
    }

    DynamicArray<Point> points(count);
    for (std::size_t i = 0; i < count; i++) {
        double angle = 2.0 * std::numbers::pi * i / count;
        points[i] = {
            width / 2 + static_cast<int>(std::round(30.0 * std::sin(angle))),
            height / 2 - static_cast<int>(std::round(8.0 * std::cos(angle)))
        };
    }

    for (std::size_t u = 0; u < count; u++) {
        for (std::size_t v = u + 1; v < count; v++) {
            if (!graph.contains_edge(u, v)) {
                continue;
            }

            Point current = points[u];
            Point target = points[v];
            int dx = std::abs(target.x - current.x);
            int dy = -std::abs(target.y - current.y);
            int sx = current.x < target.x ? 1 : -1;
            int sy = current.y < target.y ? 1 : -1;
            int error = dx + dy;

            while (true) {
                char& pixel = canvas[current.y][current.x];
                pixel = pixel == ' ' ? '.' : '+';
                if (current.x == target.x && current.y == target.y) {
                    break;
                }
                int twice = 2 * error;
                if (twice >= dy) {
                    error += dy;
                    current.x += sx;
                }
                if (twice <= dx) {
                    error += dx;
                    current.y += sy;
                }
            }
        }
    }

    for (std::size_t i = 0; i < count; i++) {
        std::string label = "[" + std::to_string(i) + "]";
        int start = points[i].x - static_cast<int>(label.size() / 2);
        canvas[points[i].y].replace(start, label.size(), label);
    }

    std::cout << "\nGraph layout (schematic):\n";
    for (const std::string& row : canvas) {
        std::cout << row << '\n';
    }
}

void print_graph(const IGraph<std::string>& graph) {
    std::cout << "\nVertices: " << graph.vertex_count()
              << " | Edges: " << graph.edge_count() << '\n';
    if (graph.is_empty()) {
        std::cout << "Graph is empty.\n";
        return;
    }

    draw_graph(graph);
    std::cout << "\nAdjacency lists:\n";
    for (std::size_t i = 0; i < graph.vertex_count(); i++) {
        std::cout << '[' << i << "] " << graph.get_value(i)
                  << " (degree " << graph.degree(i) << ") ->";
        graph.visit_neighbors(i, [](std::size_t neighbor) {
            std::cout << " [" << neighbor << ']';
        });
        std::cout << '\n';
    }
}

void print_components(const IGraph<std::string>& graph,
                      const ComponentsResult& result) {
    std::cout << "Components: " << result.component_count << '\n';
    for (std::size_t i = 0; i < graph.vertex_count(); i++) {
        std::cout << '[' << i << "] " << graph.get_value(i)
                  << " -> component " << result.components[i] << '\n';
    }
}

void compare_algorithms(const IGraph<std::string>& graph) {
    auto start = std::chrono::steady_clock::now();
    ComponentsResult bfs = GraphAlgorithms::bfs_components(graph);
    auto middle = std::chrono::steady_clock::now();
    ComponentsResult dfs = GraphAlgorithms::dfs_components(graph);
    auto end = std::chrono::steady_clock::now();

    bool match = bfs.component_count == dfs.component_count;
    for (std::size_t i = 0; match && i < graph.vertex_count(); i++) {
        match = bfs.components[i] == dfs.components[i];
    }

    std::cout << "BFS: " << std::chrono::duration_cast<std::chrono::nanoseconds>(middle - start).count()
              << " ns\nDFS: " << std::chrono::duration_cast<std::chrono::nanoseconds>(end - middle).count()
              << " ns\nResults match: " << (match ? "yes" : "no") << '\n';
    print_components(graph, bfs);
}

void print_coloring(const IGraph<std::string>& graph, const ColoringResult& result) {
    std::cout << "Colors: " << result.color_count << '\n';
    for (std::size_t i = 0; i < graph.vertex_count(); i++) {
        std::cout << '[' << i << "] " << graph.get_value(i)
                  << " -> color " << result.colors[i] << '\n';
    }
}

void compare_coloring(const IGraph<std::string>& graph) {
    auto start = std::chrono::steady_clock::now();
    ColoringResult greedy = GraphAlgorithms::greedy_coloring(graph);
    auto middle = std::chrono::steady_clock::now();
    ColoringResult largest = GraphAlgorithms::largest_first_coloring(graph);
    auto end = std::chrono::steady_clock::now();

    std::cout << "Greedy: " << greedy.color_count << " colors, "
              << std::chrono::duration_cast<std::chrono::nanoseconds>(middle - start).count() << " ns\n"
              << "Largest First: " << largest.color_count << " colors, "
              << std::chrono::duration_cast<std::chrono::nanoseconds>(end - middle).count() << " ns\n";
}

void load_example(IGraph<std::string>& graph) {
    graph.clear();
    for (const char* name : {"A", "B", "C", "D", "E", "F"}) {
        graph.add_vertex(name);
    }
    graph.add_edge(0, 1);
    graph.add_edge(1, 2);
    graph.add_edge(2, 0);
    graph.add_edge(3, 4);
}

void generate_graph(IGraph<std::string>& graph, std::size_t count,
                    std::size_t density, std::size_t seed) {
    if (density > 100) {
        throw std::invalid_argument("Density must be between 0 and 100");
    }
    graph.clear();
    for (std::size_t i = 0; i < count; i++) {
        graph.add_vertex("V" + std::to_string(i));
    }

    std::mt19937_64 engine(seed);
    std::bernoulli_distribution include(static_cast<double>(density) / 100.0);
    for (std::size_t u = 0; u < count; u++) {
        for (std::size_t v = u + 1; v < count; v++) {
            if (include(engine)) {
                graph.add_edge(u, v);
            }
        }
    }
}

int main() {
    MatrixGraph<std::string> graph;

    while (true) {
        std::cout << "\n=== GRAPH | " << graph.vertex_count() << " vertices, "
                  << graph.edge_count() << " edges ===\n"
                  << "1. Add vertex\n2. Remove vertex\n3. Add edge\n4. Remove edge\n"
                  << "5. Show graph\n6. BFS components\n7. DFS components\n"
                  << "8. Compare BFS and DFS\n9. Load example\n10. Generate random graph\n"
                  << "11. Clear graph\n12. Greedy coloring\n13. Largest First coloring\n"
                  << "14. Compare coloring algorithms\n0. Exit\n";

        std::size_t command;
        if (!read_size("Command: ", command) || command == 0) {
            return 0;
        }

        try {
            switch (command) {
                case 1: {
                    std::string value;
                    std::cout << "Vertex name: ";
                    if (!std::getline(std::cin, value)) {
                        return 0;
                    }
                    std::size_t index = graph.add_vertex(value);
                    std::cout << "Added vertex [" << index << "]\n";
                    break;
                }
                case 2: {
                    std::size_t index;
                    if (!read_size("Vertex index: ", index)) {
                        return 0;
                    }
                    std::cout << (graph.remove_vertex(index) ? "Removed." : "Vertex not found.") << '\n';
                    break;
                }
                case 3:
                case 4: {
                    std::size_t u, v;
                    if (!read_size("First index: ", u) || !read_size("Second index: ", v)) {
                        return 0;
                    }
                    bool success = command == 3 ? graph.add_edge(u, v) : graph.remove_edge(u, v);
                    std::cout << (success ? "Done." : "Operation rejected.") << '\n';
                    break;
                }
                case 5:
                    print_graph(graph);
                    break;
                case 6:
                    print_components(graph, GraphAlgorithms::bfs_components<std::string>(graph));
                    break;
                case 7:
                    print_components(graph, GraphAlgorithms::dfs_components<std::string>(graph));
                    break;
                case 8:
                    compare_algorithms(graph);
                    break;
                case 9:
                    load_example(graph);
                    print_graph(graph);
                    break;
                case 10: {
                    std::size_t count, density, seed;
                    if (!read_size("Vertex count: ", count) ||
                        !read_size("Edge probability (0-100%): ", density) ||
                        !read_size("Seed: ", seed)) {
                        return 0;
                    }
                    generate_graph(graph, count, density, seed);
                    std::cout << "Generated " << graph.vertex_count() << " vertices and "
                              << graph.edge_count() << " edges.\n";
                    break;
                }
                case 11:
                    graph.clear();
                    break;
                case 12:
                    print_coloring(graph, GraphAlgorithms::greedy_coloring<std::string>(graph));
                    break;
                case 13:
                    print_coloring(graph, GraphAlgorithms::largest_first_coloring<std::string>(graph));
                    break;
                case 14:
                    compare_coloring(graph);
                    break;
                default:
                    std::cout << "Unknown command.\n";
            }
        } catch (const std::exception& error) {
            std::cout << "Error: " << error.what() << '\n';
        }
    }
}
