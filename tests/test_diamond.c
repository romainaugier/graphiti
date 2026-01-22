/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025 - Present Romain Augier */
/* All rights reserved. */

#define GRAPHITI_DEBUG
#define GRAPHITI_IMPLEMENTATION
#include "graphiti.h"

int main(void)
{
    GraphitiGraph* graph = graphiti_new_graph();

    GraphitiNodeID start = graphiti_add_node(graph, "Initialize", 10, false);

    GraphitiNodeID top1 = graphiti_add_node(graph, "Parse Input", 11, false);
    GraphitiNodeID top2 = graphiti_add_node(graph, "Validate", 8, false);
    GraphitiNodeID middle = graphiti_add_node(graph, "Process Data", 12, false);
    GraphitiNodeID bottom1 = graphiti_add_node(graph, "Format Output", 13, false);
    GraphitiNodeID bottom2 = graphiti_add_node(graph, "Log Results", 11, false);

    GraphitiNodeID end1 = graphiti_add_node(graph, "Success", 7, true);
    GraphitiNodeID end2 = graphiti_add_node(graph, "Archive", 7, true);

    graphiti_connect_nodes(graph, start, top1);
    graphiti_connect_nodes(graph, start, top2);
    graphiti_connect_nodes(graph, top1, middle);
    graphiti_connect_nodes(graph, top2, middle);
    graphiti_connect_nodes(graph, middle, bottom1);
    graphiti_connect_nodes(graph, middle, bottom2);
    graphiti_connect_nodes(graph, bottom1, end1);
    graphiti_connect_nodes(graph, bottom2, end2);

    GraphitiOptions options;
    graphiti_default_options(&options);

    graphiti_print_graph(graph, &options);

    graphiti_delete_graph(graph);

    return 0;
}
