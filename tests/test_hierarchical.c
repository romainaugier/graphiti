/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025 - Present Romain Augier */
/* All rights reserved. */

#define GRAPHITI_DEBUG
#define GRAPHITI_IMPLEMENTATION
#include "graphiti.h"

int main(void)
{
    GraphitiGraph* graph = graphiti_new_graph();

    GraphitiNodeID root = graphiti_add_node(graph, "CEO", 3, false);

    GraphitiNodeID cto = graphiti_add_node(graph, "CTO", 3, false);
    GraphitiNodeID cfo = graphiti_add_node(graph, "CFO", 3, false);
    GraphitiNodeID coo = graphiti_add_node(graph, "COO", 3, false);

    GraphitiNodeID dev = graphiti_add_node(graph, "Development", 11, false);
    GraphitiNodeID qa = graphiti_add_node(graph, "QA", 2, false);
    GraphitiNodeID ops = graphiti_add_node(graph, "Operations", 10, false);

    GraphitiNodeID frontend = graphiti_add_node(graph, "Frontend", 8, false);
    GraphitiNodeID backend = graphiti_add_node(graph, "Backend", 7, false);
    GraphitiNodeID mobile = graphiti_add_node(graph, "Mobile", 6, true);

    graphiti_connect_nodes(graph, root, cto);
    graphiti_connect_nodes(graph, root, cfo);
    graphiti_connect_nodes(graph, root, coo);

    graphiti_connect_nodes(graph, cto, dev);
    graphiti_connect_nodes(graph, cto, qa);
    graphiti_connect_nodes(graph, cto, ops);

    graphiti_connect_nodes(graph, dev, frontend);
    graphiti_connect_nodes(graph, dev, backend);
    graphiti_connect_nodes(graph, dev, mobile);

    GraphitiOptions options;
    graphiti_default_options(&options);

    graphiti_print_graph(graph, &options);

    graphiti_delete_graph(graph);

    return 0;
}
