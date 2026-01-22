/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025 - Present Romain Augier */
/* All rights reserved. */

#define GRAPHITI_DEBUG
#define GRAPHITI_IMPLEMENTATION
#include "graphiti.h"

int main(void)
{
    GraphitiGraph* graph = graphiti_new_graph();

    GraphitiNodeID start = graphiti_add_node(graph, "Project Start", 13, false);

    GraphitiNodeID planning = graphiti_add_node(graph, "Planning Phase", 14, false);
    GraphitiNodeID design = graphiti_add_node(graph, "Design", 6, false);
    GraphitiNodeID implement = graphiti_add_node(graph, "Implementation", 14, false);
    GraphitiNodeID review = graphiti_add_node(graph, "Code Review", 11, false);
    GraphitiNodeID test = graphiti_add_node(graph, "Testing", 7, false);
    GraphitiNodeID deploy_staging = graphiti_add_node(graph, "Deploy to Staging", 17, false);
    GraphitiNodeID integration = graphiti_add_node(graph, "Integration Test", 16, false);
    GraphitiNodeID uat = graphiti_add_node(graph, "User Acceptance", 15, false);
    GraphitiNodeID deploy_prod = graphiti_add_node(graph, "Deploy to Production", 20, false);
    GraphitiNodeID monitor = graphiti_add_node(graph, "Monitoring", 10, false);
    GraphitiNodeID end = graphiti_add_node(graph, "Project Complete", 16, true);

    graphiti_connect_nodes(graph, start, planning);
    graphiti_connect_nodes(graph, planning, design);
    graphiti_connect_nodes(graph, design, implement);

    graphiti_connect_nodes(graph, implement, review);
    graphiti_connect_nodes(graph, implement, test);

    graphiti_connect_nodes(graph, review, deploy_staging);
    graphiti_connect_nodes(graph, test, deploy_staging);

    graphiti_connect_nodes(graph, deploy_staging, integration);
    graphiti_connect_nodes(graph, integration, uat);

    GraphitiNodeID fix_issues = graphiti_add_node(graph, "Fix Issues", 10, false);

    graphiti_connect_nodes(graph, uat, deploy_prod);
    graphiti_connect_nodes(graph, uat, fix_issues);
    /* TODO: add when cycles are allowed */
    /* graphiti_connect_nodes(graph, fix_issues, test); */

    graphiti_connect_nodes(graph, deploy_prod, monitor);
    graphiti_connect_nodes(graph, monitor, end);

    GraphitiOptions options;
    graphiti_default_options(&options);

    graphiti_print_graph(graph, &options);

    graphiti_delete_graph(graph);

    return 0;
}
