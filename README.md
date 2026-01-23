# graphiti

## Disclaimer

This is a work-in-progress so not everything works as expected and might break.

graphiti is a simple header-only C99 library to print ascii graphs, inspired by radare2 ascii graphs.

For now, only acyclic graphs are supported. A sanitization pass is planned to add support for graph containing cycles to be printed.

```c
#define GRAPHITI_IMPLEMENTATION
#include "graphiti.h"

int main()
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
```

Current output (non-straight lines are being worked at the moment).
```

 =-----=   =-----=
 |Start|   |Other|
 =--v--=   |Start|
    '---   =--v--=
       |      |
       |      |
       | ,----|
     =-v-v--=
     |Middle|
     =---v--=
         |
         |
         |
       =-v-=
       |End|
       =---=

```
