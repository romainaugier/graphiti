// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2025 - Present Romain Augier
// All rights reserved.

#include "graphiti.h"

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/string_view.h>

#include <cstdint>
#include <new>
#include <optional>
#include <string>
#include <string_view>

namespace nb = nanobind;
using namespace nb::literals;

namespace {

bool is_tty(const nb::object& stream)
{
    return !stream.is_none() && nb::hasattr(stream, "isatty") && nb::cast<bool>(stream.attr("isatty")());
}

class Graph
{
public:
    Graph() : _graph(graphiti_new_graph())
    {
        if(_graph == nullptr)
            throw std::bad_alloc();
    }

    ~Graph()
    {
        graphiti_delete_graph(_graph);
    }

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    std::size_t add_node(std::string_view content)
    {
        if(content.size() >= UINT32_MAX)
            throw nb::value_error("node content is too large");

        GraphitiNodeID id = graphiti_add_node(_graph, content.data(), content.size(), true);

        if(id == GRAPHITI_INVALID_NODE_ID)
            throw std::bad_alloc();

        _num_nodes++;

        return static_cast<std::size_t>(id);
    }

    void connect(std::size_t src, std::size_t dst)
    {
        if(src >= m_num_nodes || dst >= m_num_nodes)
            throw nb::index_error("invalid node id");

        if(!graphiti_connect_nodes(_graph, src, dst))
            throw std::bad_alloc();

        _num_edges++;
    }

    std::string render(const std::optional<GraphitiOptions>& options)
    {
        GraphitiOptions opts = resolve(options);
        std::size_t sz = 0;
        const char* text = graphiti_render_graph(_graph, &opts, &sz);

        if(text == nullptr)
            throw std::runtime_error("graph layout failed");

        return std::string(text, sz);
    }

    void print(const std::optional<GraphitiOptions>& options)
    {
        nb::print(nb::str(render(options).c_str()), nb::str(""));
    }

    void show(const std::optional<GraphitiOptions>& options)
    {
        nb::module_ sys = nb::module_::import_("sys");

        if(!is_tty(sys.attr("stdin")) || !is_tty(sys.attr("stdout")))
        {
            print(options);
            return;
        }

        sys.attr("stdout").attr("flush")();

        GraphitiOptions opts = resolve(options);

        nb::gil_scoped_release release;
        graphiti_graph_show(_graph, &opts);
    }

    std::size_t num_nodes() const { return _num_nodes; }

    std::size_t num_edges() const { return _num_edges; }

private:
    static GraphitiOptions resolve(const std::optional<GraphitiOptions>& options)
    {
        if(options.has_value())
            return *options;

        GraphitiOptions opts;
        graphiti_default_options(&opts);

        return opts;
    }

    GraphitiGraph* _graph;
    std::size_t _num_nodes = 0;
    std::size_t _num_edges = 0;
};

const char* direction_name(GraphitiDirection direction)
{
    return direction == GraphitiDirection_LeftRight ? "Direction.LEFT_RIGHT" : "Direction.TOP_DOWN";
}

const char* align_name(GraphitiAlign align)
{
    switch(align)
    {
        case GraphitiAlign_Left:
            return "Align.LEFT";
        case GraphitiAlign_Right:
            return "Align.RIGHT";
        default:
            return "Align.CENTER";
    }
}

} // namespace

NB_MODULE(_graphiti, m)
{
    m.doc() = "Layout, print and explore graphs in the terminal";
    m.attr("__version__") = GRAPHITI_VERSION;

    nb::enum_<GraphitiDirection>(m, "Direction")
        .value("TOP_DOWN", GraphitiDirection_TopDown)
        .value("LEFT_RIGHT", GraphitiDirection_LeftRight);

    nb::enum_<GraphitiAlign>(m, "Align")
        .value("CENTER", GraphitiAlign_Center)
        .value("LEFT", GraphitiAlign_Left)
        .value("RIGHT", GraphitiAlign_Right);

    GraphitiOptions defaults;
    graphiti_default_options(&defaults);

    nb::class_<GraphitiOptions>(m, "Options")
        .def("__init__",
             [](GraphitiOptions* self,
                GraphitiDirection direction,
                GraphitiAlign alignment,
                unsigned int max_width,
                unsigned int x_padding,
                unsigned int y_padding,
                unsigned int x_spacing,
                unsigned int y_spacing) {
                 new (self) GraphitiOptions();
                 self->direction = direction;
                 self->alignment = alignment;
                 self->max_width = max_width;
                 self->x_padding = x_padding;
                 self->y_padding = y_padding;
                 self->x_spacing = x_spacing;
                 self->y_spacing = y_spacing;
             },
             nb::kw_only(),
             "direction"_a = defaults.direction,
             "alignment"_a = defaults.alignment,
             "max_width"_a = defaults.max_width,
             "x_padding"_a = defaults.x_padding,
             "y_padding"_a = defaults.y_padding,
             "x_spacing"_a = defaults.x_spacing,
             "y_spacing"_a = defaults.y_spacing,
             "Layout options, max_width is the node content wrap width (0 disables wrapping)")
        .def_rw("direction", &GraphitiOptions::direction)
        .def_rw("alignment", &GraphitiOptions::alignment)
        .def_rw("max_width", &GraphitiOptions::max_width)
        .def_rw("x_padding", &GraphitiOptions::x_padding)
        .def_rw("y_padding", &GraphitiOptions::y_padding)
        .def_rw("x_spacing", &GraphitiOptions::x_spacing)
        .def_rw("y_spacing", &GraphitiOptions::y_spacing)
        .def("__repr__", [](const GraphitiOptions& o) {
            return std::string("Options(direction=") + direction_name(o.direction) +
                   ", alignment=" + align_name(o.alignment) +
                   ", max_width=" + std::to_string(o.max_width) +
                   ", x_padding=" + std::to_string(o.x_padding) +
                   ", y_padding=" + std::to_string(o.y_padding) +
                   ", x_spacing=" + std::to_string(o.x_spacing) +
                   ", y_spacing=" + std::to_string(o.y_spacing) + ")";
        });

    nb::class_<Graph>(m, "Graph")
        .def(nb::init<>())
        .def("add_node", &Graph::add_node, "content"_a, "Adds a node and returns its id")
        .def("connect", &Graph::connect, "src"_a, "dst"_a, "Connects src -> dst, cycles and self loops are allowed")
        .def("render", &Graph::render, "options"_a = nb::none(), "Returns the graph as text")
        .def("print", &Graph::print, "options"_a = nb::none(), "Prints the graph to sys.stdout")
        .def("show",
             &Graph::show,
             "options"_a = nb::none(),
             "Opens the interactive view (hjkl: move, n/p: next/prev, g/G: first/last, q: quit), "
             "prints the graph when not attached to a terminal")
        .def_prop_ro("num_nodes", &Graph::num_nodes)
        .def_prop_ro("num_edges", &Graph::num_edges)
        .def("__len__", &Graph::num_nodes)
        .def("__str__", [](Graph& g) { return g.render(std::nullopt); });
}
