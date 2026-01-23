# graphiti

## Disclaimer

This is a work-in-progress so not everything works as expected and might break.

graphiti is a simple header-only C99 library to print ascii graphs, inspired by radare2 ascii graphs.

For now, only acyclic graphs are supported. A sanitization pass is planned to add support for graph containing cycles to be printed.

```c
#define GRAPHITI_IMPLEMENTATION
#include "graphiti.h"

int main(void)
{
    GraphitiGraph* graph = graphiti_new_graph();

    GraphitiNodeID start = graphiti_add_node(graph, "Start", 5, false);
    GraphitiNodeID a1 = graphiti_add_node(graph, "Process A1", 10, false);
    GraphitiNodeID a2 = graphiti_add_node(graph, "Process A2", 10, false);
    GraphitiNodeID b1 = graphiti_add_node(graph, "Process B1", 10, false);
    GraphitiNodeID b2 = graphiti_add_node(graph, "Process B2", 10, false);
    GraphitiNodeID merge = graphiti_add_node(graph, "Merge Point", 11, false);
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
```

Current output (non-straight lines are being worked at the moment).
```
                                
           =-----=              
           |Start|              
           =v-v--=              
            | '-------,         
            |         |         
       ,----'         |         
 =-----v----=   =-----v----=    
 |Process A1|   |Process B1|    
 =-----v----=   =-----v----=    
       |              |         
       |              |         
       |              |         
 =-----v----=   =-----v----=    
 |Process A2|   |Process B2|    
 =-----v----=   =-----v----=    
       '---,          |         
           |          |         
           |  ,-------'         
        =--v--v-----=           
        |Merge Point|           
        =-----v-----=           
              |                 
              |                 
              |                 
        =-----v----=            
        |Validation|            
        =-----v----=            
              |                 
              |                 
              |                 
            =-v-=               
            |End|               
            =---=               
                                
```
