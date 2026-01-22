/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025 - Present Romain Augier */
/* All rights reserved. */

#define GRAPHITI_DEBUG
#define GRAPHITI_IMPLEMENTATION
#include "graphiti.h"

int main(void)
{
    GraphitiGraph* graph = graphiti_new_graph();

    GraphitiNodeID start = graphiti_add_node(graph, "Start", 5, false);
    GraphitiNodeID a1 = graphiti_add_node(graph, "Process A1", 11, false);
    GraphitiNodeID a2 = graphiti_add_node(graph, "Process A2", 11, false);
    GraphitiNodeID b1 = graphiti_add_node(graph, "Process B1", 11, false);
    GraphitiNodeID b2 = graphiti_add_node(graph, "Process B2", 11, false);
    GraphitiNodeID merge = graphiti_add_node(graph, "Merge Point", 12, false);
    GraphitiNodeID c1 = graphiti_add_node(graph, "Validation", 10, false);
    GraphitiNodeID end = graphiti_add_node(graph, "End", 3, true);

    graphiti_connect_nodes(graph, start, a1);
    graphiti_connect_nodes(graph, start, b1);
    graphiti_connect_nodes(graph, a1, a2);
    graphiti_connect_nodes(graph, b1, b2);
    graphiti_connect_nodes(graph, a2, merge);
    graphiti_connect_nodes(graph, b2, merge);
    graphiti_connect_nodes(graph, merge, c1);
    graphiti_connect_nodes(graph, c1, end);

    GraphitiOptions options;
    graphiti_default_options(&options);
    
    graphiti_print_graph(graph, &options);

    graphiti_delete_graph(graph);

    return 0;
}
