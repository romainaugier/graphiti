/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025 - Present Romain Augier */
/* All rights reserved. */

#define GRAPHITI_DEBUG
#define GRAPHITI_IMPLEMENTATION
#include "graphiti.h"

int main(void)
{
    GraphitiGraph* graph = graphiti_new_graph();

    GraphitiNodeID prev = graphiti_add_node(graph, "Data Collection", 15, false);
    GraphitiNodeID nodes[10];

    const char* steps[] = {
        "Preprocessing", "Feature Extraction", "Normalization",
        "Training", "Validation", "Testing", "Optimization",
        "Deployment", "Monitoring", "Retraining"
    };

    for(int i = 0; i < 10; i++)
    {
        nodes[i] = graphiti_add_node(graph, steps[i], strlen(steps[i]), false);

        if(i == 0)
        {
            graphiti_connect_nodes(graph, prev, nodes[i]);
        }
        else
        {
            graphiti_connect_nodes(graph, nodes[i-1], nodes[i]);
        }
    }

    GraphitiNodeID end = graphiti_add_node(graph, "Complete", 8, true);
    graphiti_connect_nodes(graph, nodes[9], end);

    GraphitiOptions options;
    graphiti_default_options(&options);

    graphiti_print_graph(graph, &options);

    graphiti_delete_graph(graph);

    return 0;
}
