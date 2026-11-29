/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025 - Present Romain Augier */
/* All rights reserved. */

#define GRAPHITI_DEBUG
#define GRAPHITI_IMPLEMENTATION
#include "graphiti.h"

int main(void)
{
    GraphitiGraph* graph = graphiti_new_graph();

    GraphitiNodeID node1 = graphiti_add_node(graph, "Start", 5, false);
    GraphitiNodeID node2 = graphiti_add_node(graph, "Other\nStart", 11, false);
    GraphitiNodeID node3 = graphiti_add_node(graph, "Middle", 6, false);
    GraphitiNodeID node4 = graphiti_add_node(graph, "End", 3, false);

    graphiti_connect_nodes(graph, node1, node3);
    graphiti_connect_nodes(graph, node2, node3);
    graphiti_connect_nodes(graph, node3, node4);

    GraphitiOptions options;
    graphiti_default_options(&options);

    graphiti_print_graph(graph, &options);

    graphiti_delete_graph(graph);

    return 0;
}
