# graphiti

[![Tests](https://github.com/romainaugier/graphiti/actions/workflows/tests.yml/badge.svg?branch=dev)](https://github.com/romainaugier/graphiti/actions/workflows/tests.yml)
[![PyPI](https://img.shields.io/pypi/v/graphiti-ascii)](https://pypi.org/project/graphiti-ascii/)

## Disclaimer

This is a work-in-progress so not everything works as expected and might break.

graphiti is a simple header-only C99 library to print and explore ascii graphs in the terminal, inspired by radare2 ascii graphs.

## Features

- Sugiyama-style layered layout (cycle removal, layering, crossing reduction, coordinate assignment, orthogonal edge routing)
- Top-down or left-right layouts (`GraphitiOptions::direction`)
- Cycles and self loops are supported, back edges leave from the output side of a node and re-enter on the input side like any other edge
- Node contents are copied into a single string arena owned by the graph
- Interactive terminal view with vim-like navigation (`graphiti_graph_show`)

## Usage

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
    graphiti_connect_nodes(graph, c1, a1);

    GraphitiOptions options;
    graphiti_default_options(&options);

    graphiti_print_graph(graph, &options);

    graphiti_delete_graph(graph);

    return 0;
}
```

Output:

```
         =-----=
         |Start|
         =-+-+-=
           | |
     ,-----' '-----------,
     | ,--------,        |
     | |        |        |
 =---v-v----=   |   =----v-----=
 |Process A1|   |   |Process B1|
 =----+-----=   |   =----+-----=
      |         |        |
      |         |        |
      |         |        |
 =----v-----=   |   =----v-----=
 |Process A2|   |   |Process B2|
 =----+-----=   |   =----+-----=
      |         |        |
      ',        '-,      |
       | ,--------+------'
       | |        |
  =----v-v----=   |
  |Merge Point|   |
  =-----+-----=   |
        |         |
        |         |
        |         |
   =----v-----=   |
   |Validation|   |
   =---+-+----=   |
       | |        |
       | '--------'
       |
     =-v-=
     |End|
     =---=
```

With `options.direction = GraphitiDirection_LeftRight` and `options.y_spacing = 1`:

```
            =----------=
         ,-->          |   =----------=    =-----------=   =----------=   =---=
 =-----= |  |Process A1+--->Process A2+---->           |   |          +--->End|
 |     +-',->          |   =----------=    |Merge Point+--->Validation|   =---=
 |Start|  | =----------=                 ,->           |   |          +-,
 |     +-,|                              | =-----------=   =----------= |
 =-----= |'-----------------------------,|                              |
         |                              '+------------------------------'
         |  =----------=   =----------=  |
         '-->Process B1+--->Process B2+--'
            =----------=   =----------=
```

## Interactive view

`graphiti_graph_show(graph, &options)` opens a full screen view of the graph in the terminal (it falls back to `graphiti_print_graph` when stdin/stdout is not a terminal).

| Key | Action |
| --- | --- |
| `h` `j` `k` `l` | Move to the neighbour node on the left/down/up/right |
| `n` / `p` | Follow the first output/input edge of the current node |
| `g` / `G` | Go to the first/last node |
| `q` | Quit |

Define `GRAPHITI_NO_TUI` before including the implementation to compile without the terminal code.

## Python

```
pip install graphiti-ascii
```

```python
import graphiti

graph = graphiti.Graph()
start = graph.add_node("Start")
loop = graph.add_node("Loop")
end = graph.add_node("End")

graph.connect(start, loop)
graph.connect(loop, loop)
graph.connect(loop, end)

print(graph.render())
graph.show(graphiti.Options(direction=graphiti.Direction.LEFT_RIGHT))
```

To build from source, clone with the nanobind submodule:

```
git clone --recursive https://github.com/romainaugier/graphiti
pip install ./graphiti
```

## Configuration macros

- `GRAPHITI_MALLOC`, `GRAPHITI_REALLOC`, `GRAPHITI_FREE`: custom allocator
- `GRAPHITI_ARENA_BLOCK_SIZE`: size of the string arena blocks (default 4096)
- `GRAPHITI_ORDERING_ITERATIONS`: crossing reduction sweeps (default 24)
- `GRAPHITI_POSITIONING_ITERATIONS`: coordinate assignment sweeps (default 8)

## Releasing

The version lives in `CMakeLists.txt` (`project(graphiti VERSION x.y.z)`) and is also used for the Python package. Every push to `main` checks whether the tag `vx.y.z` exists; if not, tests run, wheels are built and published to PyPI, and a GitHub release with `graphiti.h` attached is created.
