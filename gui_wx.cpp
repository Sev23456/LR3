#include "Graph_Matrix.h"
#include "GraphAlgorithms.h"

#include <wx/wx.h>
#include <wx/dcbuffer.h>
#include <wx/image.h>
#include <wx/listctrl.h>
#include <wx/spinctrl.h>
#include <wx/timer.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <functional>
#include <limits>
#include <numbers>
#include <random>
#include <string>
#include <utility>

namespace {

constexpr std::size_t no_vertex = std::numeric_limits<std::size_t>::max();

wxString number(std::size_t value) {
    return wxString::FromUTF8(std::to_string(value));
}

wxString vertex_name(const std::string& value) {
    return wxString::FromUTF8(value);
}

wxColour label_colour(std::size_t index) {
    static const std::array<wxColour, 10> palette = {
        wxColour(41, 99, 193), wxColour(29, 145, 100),
        wxColour(194, 93, 45), wxColour(128, 83, 182),
        wxColour(36, 136, 156), wxColour(183, 68, 108),
        wxColour(115, 130, 46), wxColour(82, 93, 146),
        wxColour(165, 107, 40), wxColour(86, 112, 112)
    };
    if (index == 0) return wxColour(69, 82, 103);
    if (index <= palette.size()) {
        return palette[index - 1];
    }
    double hue = std::fmod(index * 0.618033988749895, 1.0);
    wxImage::RGBValue rgb = wxImage::HSVtoRGB(wxImage::HSVValue(hue, 0.65, 0.72));
    return wxColour(rgb.red, rgb.green, rgb.blue);
}

enum class DisplayMode { None, Components, Coloring };

class GraphCanvas : public wxPanel {
private:
    const IGraph<std::string>& graph_;
    const DynamicArray<std::size_t>* labels_ = nullptr;
    DisplayMode mode_ = DisplayMode::None;
    std::size_t selected_ = no_vertex;
    std::function<void(std::size_t)> select_;

    int node_radius() const {
        std::size_t count = graph_.vertex_count();
        if (count <= 12) return 23;
        if (count <= 24) return 16;
        return 10;
    }

    DynamicArray<wxPoint> positions() const {
        std::size_t count = graph_.vertex_count();
        DynamicArray<wxPoint> points(count);
        wxSize size = GetClientSize();
        int cx = size.x / 2;
        int cy = size.y / 2 + 8;
        int rx = std::max(5, cx - 65);
        int ry = std::max(5, cy - 65);

        if (count == 1) {
            points[0] = wxPoint(cx, cy);
            return points;
        }

        for (std::size_t i = 0; i < count; i++) {
            double angle = 2.0 * std::numbers::pi * i / count;
            points[i] = wxPoint(
                cx + static_cast<int>(std::round(rx * std::sin(angle))),
                cy - static_cast<int>(std::round(ry * std::cos(angle)))
            );
        }
        return points;
    }

    void on_paint(wxPaintEvent&) {
        wxAutoBufferedPaintDC dc(this);
        dc.SetBackground(wxBrush(wxColour(250, 252, 255)));
        dc.Clear();
        wxSize size = GetClientSize();
        const std::size_t count = graph_.vertex_count();
        dc.SetTextForeground(wxColour(69, 82, 103));
        dc.SetFont(wxFontInfo(10).Family(wxFONTFAMILY_SWISS));

        if (count == 0 || count > 80) {
            wxString message = count == 0
                ? "Add vertices or load an example"
                : "Graph is too large for the circular view. Use the vertex table.";
            wxSize extent = dc.GetTextExtent(message);
            dc.DrawText(message, std::max(8, (size.x - extent.x) / 2), size.y / 2);
            return;
        }

        dc.DrawText(mode_ == DisplayMode::Coloring ? "Vertex coloring" :
                    mode_ == DisplayMode::Components ? "Color: connected component" :
                    "Click a vertex to select it", 14, 10);
        DynamicArray<wxPoint> points = positions();
        dc.SetPen(wxPen(wxColour(172, 185, 204), count <= 24 ? 2 : 1));
        for (std::size_t u = 0; u < count; u++) {
            graph_.visit_neighbors(u, [&](std::size_t v) {
                if (u < v) {
                    dc.DrawLine(points[u], points[v]);
                }
            });
        }

        int radius = node_radius();
        for (std::size_t i = 0; i < count; i++) {
            wxColour fill = labels_ ? label_colour((*labels_)[i]) : wxColour(41, 99, 193);
            if (selected_ == i) {
                dc.SetPen(wxPen(wxColour(34, 46, 64), 3));
                dc.SetBrush(*wxTRANSPARENT_BRUSH);
                dc.DrawCircle(points[i], radius + 5);
            }
            dc.SetPen(wxPen(wxColour(255, 255, 255), 2));
            dc.SetBrush(wxBrush(fill));
            dc.DrawCircle(points[i], radius);

            if (count <= 40) {
                wxString label = number(i);
                dc.SetTextForeground(*wxWHITE);
                dc.SetFont(wxFontInfo(count <= 24 ? 11 : 8).Bold());
                wxSize extent = dc.GetTextExtent(label);
                dc.DrawText(label, points[i].x - extent.x / 2,
                            points[i].y - extent.y / 2);
            }

            if (count <= 12) {
                wxString label = vertex_name(graph_.get_value(i));
                if (label.length() > 14) label = label.Left(11) + "...";
                dc.SetFont(wxFontInfo(10));
                dc.SetTextForeground(wxColour(46, 57, 75));
                wxSize extent = dc.GetTextExtent(label);
                dc.DrawText(label, points[i].x - extent.x / 2,
                            points[i].y + radius + 7);
            }
        }
    }

    void on_click(wxMouseEvent& event) {
        if (graph_.vertex_count() == 0 || graph_.vertex_count() > 80) return;
        DynamicArray<wxPoint> points = positions();
        int radius = node_radius() + 5;
        wxPoint click = event.GetPosition();
        std::size_t best = no_vertex;
        int best_distance = radius * radius + 1;
        for (std::size_t i = 0; i < points.get_size(); i++) {
            int dx = points[i].x - click.x;
            int dy = points[i].y - click.y;
            int distance = dx * dx + dy * dy;
            if (distance < best_distance) {
                best = i;
                best_distance = distance;
            }
        }
        select_(best);
    }

public:
    GraphCanvas(wxWindow* parent, const IGraph<std::string>& graph,
                const std::function<void(std::size_t)>& select)
        : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE),
          graph_(graph), select_(select) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(wxSize(420, 290));
        Bind(wxEVT_PAINT, &GraphCanvas::on_paint, this);
        Bind(wxEVT_LEFT_DOWN, &GraphCanvas::on_click, this);
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            Refresh();
            event.Skip();
        });
    }

    void update(const DynamicArray<std::size_t>* labels, DisplayMode mode, std::size_t selected) {
        labels_ = labels;
        mode_ = mode;
        selected_ = selected;
        Refresh();
    }
};

class GraphFrame : public wxFrame {
private:
    MatrixGraph<std::string> graph_;
    DynamicArray<std::size_t> labels_;
    DisplayMode mode_ = DisplayMode::None;
    std::size_t selected_ = no_vertex;
    bool rebuilding_ = false;

    GraphCanvas* canvas_ = nullptr;
    wxStaticText* summary_ = nullptr;
    wxStaticText* algorithm_result_ = nullptr;
    wxTextCtrl* name_ = nullptr;
    wxChoice* first_ = nullptr;
    wxChoice* second_ = nullptr;
    wxListCtrl* vertices_ = nullptr;
    wxTextCtrl* neighbors_ = nullptr;
    wxSpinCtrl* size_ = nullptr;
    wxSpinCtrl* density_ = nullptr;
    wxSpinCtrl* seed_ = nullptr;
    wxTimer smoke_timer_;

    wxButton* button(wxWindow* parent, wxSizer* sizer, const wxString& label,
                     const std::function<void()>& action) {
        wxButton* control = new wxButton(parent, wxID_ANY, label);
        control->Bind(wxEVT_BUTTON, [action](wxCommandEvent&) { action(); });
        sizer->Add(control, 0, wxEXPAND | wxTOP, 5);
        return control;
    }

    void update_canvas() {
        canvas_->update(mode_ == DisplayMode::None ? nullptr : &labels_, mode_, selected_);
    }

    void show_neighbors() {
        if (!graph_.contains_vertex(selected_)) {
            neighbors_->ChangeValue("Select a vertex to see its neighbors.");
            return;
        }
        wxString text = "Neighbors of [" + number(selected_) + "]: ";
        bool empty = true;
        graph_.visit_neighbors(selected_, [&](std::size_t v) {
            if (!empty) text += ", ";
            text += "[" + number(v) + "] " + vertex_name(graph_.get_value(v));
            empty = false;
        });
        if (empty) text += "none";
        neighbors_->ChangeValue(text);
    }

    void select_vertex(std::size_t index) {
        selected_ = graph_.contains_vertex(index) ? index : no_vertex;
        rebuilding_ = true;
        long previous = vertices_->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        if (previous != -1) vertices_->SetItemState(previous, 0, wxLIST_STATE_SELECTED);
        if (selected_ != no_vertex) {
            long row = static_cast<long>(selected_);
            vertices_->SetItemState(row, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED,
                                     wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            vertices_->EnsureVisible(row);
            first_->SetSelection(static_cast<int>(selected_));
        }
        rebuilding_ = false;
        show_neighbors();
        update_canvas();
    }

    void refresh_table() {
        rebuilding_ = true;
        vertices_->Freeze();
        vertices_->DeleteAllItems();
        wxListItem column;
        column.SetText(mode_ == DisplayMode::Coloring ? "Color" : "Component");
        vertices_->SetColumn(3, column);
        for (std::size_t i = 0; i < graph_.vertex_count(); i++) {
            long row = vertices_->InsertItem(static_cast<long>(i), number(i));
            vertices_->SetItem(row, 1, vertex_name(graph_.get_value(i)));
            vertices_->SetItem(row, 2, number(graph_.degree(i)));
            vertices_->SetItem(row, 3, mode_ != DisplayMode::None ? number(labels_[i]) : wxString("-"));
            if (mode_ != DisplayMode::None) {
                vertices_->SetItemTextColour(row, label_colour(labels_[i]));
            }
        }
        vertices_->Thaw();
        rebuilding_ = false;
        select_vertex(selected_);
    }

    void refresh_graph() {
        bool was_valid = graph_.contains_vertex(selected_);
        if (!was_valid) selected_ = no_vertex;
        mode_ = DisplayMode::None;
        labels_ = DynamicArray<std::size_t>{};
        algorithm_result_->SetLabel("Choose a graph algorithm.");
        summary_->SetLabel(number(graph_.vertex_count()) + " vertices   |   " +
                           number(graph_.edge_count()) + " edges");

        first_->Clear();
        second_->Clear();
        for (std::size_t i = 0; i < graph_.vertex_count(); i++) {
            wxString text = "[" + number(i) + "] " + vertex_name(graph_.get_value(i));
            first_->Append(text);
            second_->Append(text);
        }
        if (graph_.vertex_count() != 0) {
            first_->SetSelection(0);
            second_->SetSelection(graph_.vertex_count() > 1 ? 1 : 0);
        }
        refresh_table();
        Layout();
    }

    void mutate(const std::function<void()>& action) {
        try {
            action();
        } catch (const std::exception& exception) {
            wxMessageBox(wxString::FromUTF8(exception.what()), "Graph error", wxOK | wxICON_ERROR, this);
        }
        refresh_graph();
    }

    void add_vertex() {
        if (name_->GetValue().IsEmpty()) {
            SetStatusText("Enter a vertex name.");
            return;
        }
        mutate([&] {
            selected_ = graph_.add_vertex(name_->GetValue().ToStdString(wxConvUTF8));
            name_->Clear();
            SetStatusText("Vertex added.");
        });
    }

    void remove_vertex() {
        if (selected_ == no_vertex) {
            SetStatusText("Select a vertex in the graph or table first.");
            return;
        }
        mutate([&] {
            if (graph_.remove_vertex(selected_)) {
                selected_ = no_vertex;
                SetStatusText("Vertex removed; the last vertex fills the vacant index.");
            }
        });
    }

    void edit_edge(bool add) {
        int u = first_->GetSelection();
        int v = second_->GetSelection();
        if (u == wxNOT_FOUND || v == wxNOT_FOUND) {
            SetStatusText("Choose both endpoints.");
            return;
        }
        mutate([&] {
            bool success = add ? graph_.add_edge(u, v) : graph_.remove_edge(u, v);
            SetStatusText(success ? (add ? "Edge added." : "Edge removed.")
                                  : "Operation rejected: check endpoints or edge existence.");
        });
    }

    void load_example() {
        mutate([&] {
            graph_.clear();
            selected_ = no_vertex;
            for (const char* value : {"A", "B", "C", "D", "E", "F"}) graph_.add_vertex(value);
            graph_.add_edge(0, 1);
            graph_.add_edge(1, 2);
            graph_.add_edge(2, 0);
            graph_.add_edge(3, 4);
            SetStatusText("Example loaded: two connected groups and one isolated vertex.");
        });
    }

    void generate_graph() {
        mutate([&] {
            graph_.clear();
            selected_ = no_vertex;
            std::size_t count = static_cast<std::size_t>(size_->GetValue());
            for (std::size_t i = 0; i < count; i++) graph_.add_vertex("V" + std::to_string(i));
            std::mt19937_64 engine(static_cast<std::size_t>(seed_->GetValue()));
            std::bernoulli_distribution include(density_->GetValue() / 100.0);
            for (std::size_t u = 0; u < count; u++) {
                for (std::size_t v = u + 1; v < count; v++) {
                    if (include(engine)) graph_.add_edge(u, v);
                }
            }
            SetStatusText("Random graph generated.");
        });
    }

    void run_algorithm(bool depth_first) {
        try {
            auto start = std::chrono::steady_clock::now();
            ComponentsResult result = depth_first ? GraphAlgorithms::dfs_components<std::string>(graph_)
                                  : GraphAlgorithms::bfs_components<std::string>(graph_);
            auto end = std::chrono::steady_clock::now();
            labels_ = std::move(result.components);
            mode_ = DisplayMode::Components;
            auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            algorithm_result_->SetLabel(wxString(depth_first ? "DFS" : "BFS") + ": " +
                number(result.component_count) + " components   |   " + number(elapsed) + " ns");
            refresh_table();
            Layout();
            SetStatusText("Vertices are colored by connected component.");
        } catch (const std::exception& exception) {
            wxMessageBox(wxString::FromUTF8(exception.what()), "Algorithm error", wxOK | wxICON_ERROR, this);
        }
    }

    void compare_algorithms() {
        try {
            auto start = std::chrono::steady_clock::now();
            ComponentsResult bfs = GraphAlgorithms::bfs_components<std::string>(graph_);
            auto middle = std::chrono::steady_clock::now();
            ComponentsResult dfs = GraphAlgorithms::dfs_components<std::string>(graph_);
            auto end = std::chrono::steady_clock::now();
            bool equal = bfs.component_count == dfs.component_count;
            for (std::size_t i = 0; equal && i < graph_.vertex_count(); i++) {
                equal = bfs.components[i] == dfs.components[i];
            }
            labels_ = std::move(bfs.components);
            mode_ = DisplayMode::Components;
            auto bfs_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(middle - start).count();
            auto dfs_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - middle).count();
            algorithm_result_->SetLabel("BFS: " + number(bfs_ns) + " ns   |   DFS: " + number(dfs_ns) +
                " ns   |   " + number(bfs.component_count) + " components");
            SetStatusText(equal ? "BFS and DFS results match (single-run timing)." : "Algorithm results differ!");
            refresh_table();
            Layout();
        } catch (const std::exception& exception) {
            wxMessageBox(wxString::FromUTF8(exception.what()), "Algorithm error", wxOK | wxICON_ERROR, this);
        }
    }

    void run_coloring(bool largest_first) {
        try {
            auto start = std::chrono::steady_clock::now();
            ColoringResult result = largest_first ? GraphAlgorithms::largest_first_coloring<std::string>(graph_)
                                                  : GraphAlgorithms::greedy_coloring<std::string>(graph_);
            auto end = std::chrono::steady_clock::now();
            labels_ = std::move(result.colors);
            mode_ = DisplayMode::Coloring;
            auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            algorithm_result_->SetLabel(wxString(largest_first ? "Largest First" : "Greedy") + ": " +
                number(result.color_count) + " colors   |   " + number(elapsed) + " ns");
            SetStatusText("Adjacent vertices have different colors. Minimum is not guaranteed.");
            refresh_table();
            Layout();
        } catch (const std::exception& exception) {
            wxMessageBox(wxString::FromUTF8(exception.what()), "Algorithm error", wxOK | wxICON_ERROR, this);
        }
    }

    void compare_coloring() {
        try {
            auto start = std::chrono::steady_clock::now();
            ColoringResult greedy = GraphAlgorithms::greedy_coloring<std::string>(graph_);
            auto middle = std::chrono::steady_clock::now();
            ColoringResult largest = GraphAlgorithms::largest_first_coloring<std::string>(graph_);
            auto end = std::chrono::steady_clock::now();
            bool use_largest = largest.color_count < greedy.color_count;
            labels_ = use_largest ? std::move(largest.colors) : std::move(greedy.colors);
            mode_ = DisplayMode::Coloring;
            auto greedy_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(middle - start).count();
            auto largest_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - middle).count();
            algorithm_result_->SetLabel("Greedy: " + number(greedy.color_count) + " colors, " + number(greedy_ns) +
                " ns\nLargest First: " + number(largest.color_count) + " colors, " + number(largest_ns) + " ns");
            SetStatusText(use_largest ? "Showing Largest First coloring." : "Showing Greedy coloring.");
            refresh_table();
            Layout();
        } catch (const std::exception& exception) {
            wxMessageBox(wxString::FromUTF8(exception.what()), "Algorithm error", wxOK | wxICON_ERROR, this);
        }
    }

public:
    GraphFrame() : wxFrame(nullptr, wxID_ANY, "LR-3 | Graph Explorer", wxDefaultPosition, wxSize(1120, 810)),
                   smoke_timer_(this) {
        SetMinSize(wxSize(860, 700));
        wxPanel* root = new wxPanel(this);
        wxBoxSizer* layout = new wxBoxSizer(wxVERTICAL);
        wxBoxSizer* heading = new wxBoxSizer(wxHORIZONTAL);
        wxStaticText* title = new wxStaticText(root, wxID_ANY, "Graph Explorer");
        title->SetFont(wxFontInfo(21).Bold());
        summary_ = new wxStaticText(root, wxID_ANY, "");
        summary_->SetForegroundColour(wxColour(69, 82, 103));
        heading->Add(title, 0, wxALIGN_CENTER_VERTICAL);
        heading->AddStretchSpacer();
        heading->Add(summary_, 0, wxALIGN_CENTER_VERTICAL);
        layout->Add(heading, 0, wxEXPAND | wxALL, 16);

        wxBoxSizer* content = new wxBoxSizer(wxHORIZONTAL);
        wxBoxSizer* controls = new wxBoxSizer(wxVERTICAL);
        wxStaticBoxSizer* vertex_box = new wxStaticBoxSizer(wxVERTICAL, root, "Vertices");
        name_ = new wxTextCtrl(vertex_box->GetStaticBox(), wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
        name_->SetHint("Vertex name");
        name_->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) { add_vertex(); });
        vertex_box->Add(name_, 0, wxEXPAND);
        button(vertex_box->GetStaticBox(), vertex_box, "Add vertex", [this] { add_vertex(); });
        button(vertex_box->GetStaticBox(), vertex_box, "Remove selected vertex", [this] { remove_vertex(); });
        controls->Add(vertex_box, 0, wxEXPAND | wxBOTTOM, 9);

        wxStaticBoxSizer* edge_box = new wxStaticBoxSizer(wxVERTICAL, root, "Edges");
        first_ = new wxChoice(edge_box->GetStaticBox(), wxID_ANY);
        second_ = new wxChoice(edge_box->GetStaticBox(), wxID_ANY);
        edge_box->Add(first_, 0, wxEXPAND | wxBOTTOM, 5);
        edge_box->Add(second_, 0, wxEXPAND);
        button(edge_box->GetStaticBox(), edge_box, "Add edge", [this] { edit_edge(true); });
        button(edge_box->GetStaticBox(), edge_box, "Remove edge", [this] { edit_edge(false); });
        controls->Add(edge_box, 0, wxEXPAND | wxBOTTOM, 9);

        wxStaticBoxSizer* data_box = new wxStaticBoxSizer(wxVERTICAL, root, "Data");
        wxWindow* data_parent = data_box->GetStaticBox();
        wxFlexGridSizer* settings = new wxFlexGridSizer(2, 5, 8);
        settings->AddGrowableCol(1);
        size_ = new wxSpinCtrl(data_parent, wxID_ANY, "15", wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 200, 15);
        density_ = new wxSpinCtrl(data_parent, wxID_ANY, "15", wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 15);
        seed_ = new wxSpinCtrl(data_parent, wxID_ANY, "42", wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 2147483647, 42);
        settings->Add(new wxStaticText(data_parent, wxID_ANY, "Vertices"), 0, wxALIGN_CENTER_VERTICAL);
        settings->Add(size_, 1, wxEXPAND);
        settings->Add(new wxStaticText(data_parent, wxID_ANY, "Edge chance %"), 0, wxALIGN_CENTER_VERTICAL);
        settings->Add(density_, 1, wxEXPAND);
        settings->Add(new wxStaticText(data_parent, wxID_ANY, "Seed"), 0, wxALIGN_CENTER_VERTICAL);
        settings->Add(seed_, 1, wxEXPAND);
        data_box->Add(settings, 0, wxEXPAND | wxTOP, 2);
        button(data_parent, data_box, "Generate graph", [this] { generate_graph(); });
        button(data_parent, data_box, "Load example", [this] { load_example(); });
        button(data_parent, data_box, "Clear graph", [this] {
            mutate([&] { graph_.clear(); selected_ = no_vertex; SetStatusText("Graph cleared."); });
        });
        controls->Add(data_box, 0, wxEXPAND | wxBOTTOM, 9);

        wxStaticBoxSizer* algo_box = new wxStaticBoxSizer(wxVERTICAL, root, "Connected components");
        wxBoxSizer* component_row = new wxBoxSizer(wxHORIZONTAL);
        button(algo_box->GetStaticBox(), component_row, "BFS", [this] { run_algorithm(false); });
        button(algo_box->GetStaticBox(), component_row, "DFS", [this] { run_algorithm(true); });
        button(algo_box->GetStaticBox(), component_row, "Compare", [this] { compare_algorithms(); });
        algo_box->Add(component_row, 0, wxEXPAND);
        controls->Add(algo_box, 0, wxEXPAND | wxBOTTOM, 9);

        wxStaticBoxSizer* coloring_box = new wxStaticBoxSizer(wxVERTICAL, root, "Vertex coloring");
        wxBoxSizer* coloring_row = new wxBoxSizer(wxHORIZONTAL);
        button(coloring_box->GetStaticBox(), coloring_row, "Greedy", [this] { run_coloring(false); });
        button(coloring_box->GetStaticBox(), coloring_row, "Largest First", [this] { run_coloring(true); });
        button(coloring_box->GetStaticBox(), coloring_row, "Compare", [this] { compare_coloring(); });
        coloring_box->Add(coloring_row, 0, wxEXPAND);
        controls->Add(coloring_box, 0, wxEXPAND);
        controls->SetMinSize(wxSize(260, -1));
        content->Add(controls, 0, wxEXPAND | wxRIGHT, 14);

        wxBoxSizer* workspace = new wxBoxSizer(wxVERTICAL);
        canvas_ = new GraphCanvas(root, graph_, [this](std::size_t index) { select_vertex(index); });
        workspace->Add(canvas_, 1, wxEXPAND);
        algorithm_result_ = new wxStaticText(root, wxID_ANY, "");
        algorithm_result_->SetFont(wxFontInfo(11).Bold());
        workspace->Add(algorithm_result_, 0, wxEXPAND | wxTOP | wxBOTTOM, 10);

        vertices_ = new wxListCtrl(root, wxID_ANY, wxDefaultPosition, wxSize(-1, 180),
                                    wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_HRULES);
        vertices_->AppendColumn("Index", wxLIST_FORMAT_LEFT, 65);
        vertices_->AppendColumn("Vertex", wxLIST_FORMAT_LEFT, 190);
        vertices_->AppendColumn("Degree", wxLIST_FORMAT_LEFT, 80);
        vertices_->AppendColumn("Component", wxLIST_FORMAT_LEFT, 115);
        vertices_->Bind(wxEVT_LIST_ITEM_SELECTED, [this](wxListEvent& event) {
            if (!rebuilding_) {
                selected_ = static_cast<std::size_t>(event.GetIndex());
                first_->SetSelection(static_cast<int>(selected_));
                show_neighbors();
                update_canvas();
            }
        });
        workspace->Add(vertices_, 0, wxEXPAND);
        neighbors_ = new wxTextCtrl(root, wxID_ANY, "", wxDefaultPosition, wxSize(-1, 48),
                                    wxTE_READONLY | wxTE_MULTILINE | wxTE_WORDWRAP);
        workspace->Add(neighbors_, 0, wxTOP | wxEXPAND, 8);
        content->Add(workspace, 1, wxEXPAND);
        layout->Add(content, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 16);
        root->SetSizer(layout);
        CreateStatusBar();
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { Close(); }, smoke_timer_.GetId());
        load_example();
        Centre();
    }

    void smoke_test() {
        compare_algorithms();
        run_coloring(false);
        run_coloring(true);
        compare_coloring();
        smoke_timer_.StartOnce(400);
    }
};

class GraphApp : public wxApp {
public:
    bool OnInit() override {
        GraphFrame* frame = new GraphFrame();
        frame->Show();
        if (argc > 1 && wxString(argv[1]) == "--smoke-test") frame->smoke_test();
        return true;
    }
};

} // namespace

wxIMPLEMENT_APP(GraphApp);
