/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025 - Present Romain Augier */
/* All rights reserved. */

#define GRAPHITI_DEBUG
#define GRAPHITI_IMPLEMENTATION
#include "graphiti.h"

int main(void)
{
    GraphitiGraph* graph = graphiti_new_graph();

    GraphitiNodeID entry = graphiti_add_node(graph, "entry", 5, true);
    GraphitiNodeID header = graphiti_add_node(graph, "loop.header", 11, true);
    GraphitiNodeID body = graphiti_add_node(graph, "loop.body", 9, true);
    GraphitiNodeID inner = graphiti_add_node(graph, "inner\nspin", 10, true);
    GraphitiNodeID latch = graphiti_add_node(graph, "loop.latch", 10, true);
    GraphitiNodeID exit = graphiti_add_node(graph, "exit", 4, true);

    graphiti_connect_nodes(graph, entry, header);
    graphiti_connect_nodes(graph, header, body);
    graphiti_connect_nodes(graph, header, exit);
    graphiti_connect_nodes(graph, body, inner);
    graphiti_connect_nodes(graph, inner, inner);
    graphiti_connect_nodes(graph, inner, latch);
    graphiti_connect_nodes(graph, body, latch);
    graphiti_connect_nodes(graph, latch, header);

    GraphitiOptions options;
    graphiti_default_options(&options);

    graphiti_print_graph(graph, &options);

    options.direction = GraphitiDirection_LeftRight;
    options.y_spacing = 1;

    graphiti_print_graph(graph, &options);

    graphiti_delete_graph(graph);

    return 0;
}
