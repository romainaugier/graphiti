/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025 - Present Romain Augier */
/* All rights reserved. */

#if !defined(__GRAPHITI_HEADER)
#define __GRAPHITI_HEADER

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/*
 * Sugiyama-style layered layout:
 *     1. cycle removal (backward edges inside strongly connected components become back edges)
 *     2. layering (longest path, sources pulled down to their children)
 *     3. dummy nodes insertion for edges spanning multiple layers
 *     4. crossing reduction (barycenter sweeps)
 *     5. coordinate assignment (weighted isotonic regression sweeps)
 *     6. orthogonal edge routing on per-channel tracks
 *
 * References:
 *     - https://www.graphviz.org/documentation/TSE93.pdf
 *     - Barth, Juenger, Mutzel: Simple and Efficient Bilayer Cross Counting
 */

/**************/
/* Public API */
/**************/

#if defined(__cplusplus)
extern "C" {
#endif /* defined(__cplusplus) */

typedef struct GraphitiGraph GraphitiGraph;
typedef unsigned long long GraphitiNodeID;

#define GRAPHITI_INVALID_NODE_ID 0xffffffffffffffffull

typedef enum {
    GraphitiAlign_Center,
    GraphitiAlign_Right,
    GraphitiAlign_Left,
} GraphitiAlign;

typedef enum {
    GraphitiDirection_TopDown,
    GraphitiDirection_LeftRight,
} GraphitiDirection;

typedef struct {
    /* Maximum width of a node content before wrapping, 0 disables wrapping */
    unsigned int max_width;
    unsigned int x_padding;
    unsigned int y_padding;
    unsigned int x_spacing;
    unsigned int y_spacing;
    /* Alignment of the content inside nodes */
    GraphitiAlign alignment;
    GraphitiDirection direction;
} GraphitiOptions;

/*
 * Initializes default options
 */
void graphiti_default_options(GraphitiOptions* options);

/*
 * Create and allocates a new graph.
 */
GraphitiGraph* graphiti_new_graph(void);

/*
 * Delete and release an allocated graph
 */
void graphiti_delete_graph(GraphitiGraph* graph);

/*
 * If copy_content is set to true, the content is copied in the graph string arena.
 * If the passed content oulives the graph, it's better to avoid copying it so you can set it to false.
 */
GraphitiNodeID graphiti_add_node(GraphitiGraph* graph,
                                 const char* content,
                                 size_t content_sz,
                                 bool copy_content);

/*
 * Connects out -> in. Cycles and self loops are allowed.
 */
bool graphiti_connect_nodes(GraphitiGraph* graph,
                            GraphitiNodeID out,
                            GraphitiNodeID in);

/*
 * Lays out the graph and returns its text (lines separated by '\n'), or NULL on
 * failure. The returned buffer is owned by the graph and stays valid until
 * the next layout or the deletion of the graph. sz can be NULL.
 */
const char* graphiti_render_graph(GraphitiGraph* graph,
                                  GraphitiOptions* options,
                                  size_t* sz);

/*
 * Prints the graph to stdout
 */
void graphiti_print_graph(GraphitiGraph* graph,
                          GraphitiOptions* options);

/*
 * Opens an interactive terminal view of the graph (falls back to
 * graphiti_print_graph when stdin/stdout is not a terminal)
 *
 * h/j/k/l: move to the neighbour node (left/down/up/right)
 * n/p: follow the first output/input edge
 * g/G: first/last node
 * q: quit
 */
void graphiti_graph_show(GraphitiGraph* graph,
                         GraphitiOptions* options);

#if defined(__cplusplus)
}
#endif /* defined(__cplusplus) */

/**************************/
/* Private Implementation */
/**************************/

#if defined(GRAPHITI_IMPLEMENTATION)

#if !defined(GRAPHITI_NO_TUI)
#if defined(_WIN32)
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif /* !defined(WIN32_LEAN_AND_MEAN) */
#if !defined(NOMINMAX)
#define NOMINMAX
#endif /* !defined(NOMINMAX) */
#include <windows.h>
#include <conio.h>
#include <io.h>
#else
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>
#endif /* defined(_WIN32) */
#endif /* !defined(GRAPHITI_NO_TUI) */

#define GRAPHITI_GRAPH_INITIAL_CAPACITY 16

#define GRAPHITI_GOLDEN_RATIO ((double)1.6180339887498948482045868343656381177203091798057628)

#if !defined(GRAPHITI_MALLOC)
#define GRAPHITI_MALLOC malloc
#endif /* !defined(GRAPHITI_MALLOC) */

#if !defined(GRAPHITI_REALLOC)
#define GRAPHITI_REALLOC realloc
#endif /* !defined(GRAPHITI_REALLOC) */

#if !defined(GRAPHITI_FREE)
#define GRAPHITI_FREE free
#endif /* !defined(GRAPHITI_FREE) */

#if defined(_MSC_VER)
#include <stdlib.h>
#define GRAPHITI_ALLOCA(sz) _malloca((sz))
#elif defined(__clang__) || defined(__GNUC__)
#include <alloca.h>
#define GRAPHITI_ALLOCA(sz) alloca((sz))
#endif /* defined(_MSC_VER) */

#if !defined(GRAPHITI_ARENA_BLOCK_SIZE)
#define GRAPHITI_ARENA_BLOCK_SIZE 4096
#endif /* !defined(GRAPHITI_ARENA_BLOCK_SIZE) */

#if !defined(GRAPHITI_ORDERING_ITERATIONS)
#define GRAPHITI_ORDERING_ITERATIONS 24
#endif /* !defined(GRAPHITI_ORDERING_ITERATIONS) */

#if !defined(GRAPHITI_POSITIONING_ITERATIONS)
#define GRAPHITI_POSITIONING_ITERATIONS 8
#endif /* !defined(GRAPHITI_POSITIONING_ITERATIONS) */

/*******************/
/* Useful typedefs */

typedef unsigned char u8;
typedef char i8;
typedef unsigned short u16;
typedef short i16;
typedef unsigned int u32;
typedef int i32;
typedef unsigned long long u64;
typedef long long i64;

#define GRAPHITI_U32_MAX 0xffffffffu
#define GRAPHITI_U64_MAX 0xffffffffffffffffull
#define GRAPHITI_I64_MAX 0x7fffffffffffffffll

/*****************/
/* Useful macros */

#define GRAPHITI_UNUSED(x) ((void)x)

void graphiti_err(const char* msg, ...)
{
    va_list v;
    va_start(v, msg);
    vfprintf(stderr, msg, v);
    va_end(v);
}

#define GRAPHITI_ASSERT(expr, msg) \
    if(!(expr)) { fprintf(stderr, "Graphiti Assertion failed: %s (%s at line: %d)", msg, __FILE__, __LINE__); abort(); }

void graphiti_dbg(const char* msg, ...)
{
#if defined(GRAPHITI_DEBUG)
    va_list v;
    va_start(v, msg);
    vfprintf(stdout, msg, v);
    va_end(v);

    fflush(stdout);
#else
    GRAPHITI_UNUSED(msg);
#endif /* defined(GRAPHITI_DEBUG) */
}

#define GRAPHITI_MIN(lhs, rhs) ((lhs) < (rhs) ? (lhs) : (rhs))
#define GRAPHITI_MAX(lhs, rhs) ((lhs) > (rhs) ? (lhs) : (rhs))

/******************************************/

#if !defined(GRAPHITI_NODE_CORNER_CHAR)
#define GRAPHITI_NODE_CORNER_CHAR '='
#endif /* !defined(GRAPHITI_NODE_CORNER_CHAR) */

#if !defined(GRAPHITI_NODE_HORIZONTAL_CHAR)
#define GRAPHITI_NODE_HORIZONTAL_CHAR '-'
#endif /* !defined(GRAPHITI_NODE_HORIZONTAL_CHAR) */

#if !defined(GRAPHITI_NODE_VERTICAL_CHAR)
#define GRAPHITI_NODE_VERTICAL_CHAR '|'
#endif /* !defined(GRAPHITI_NODE_VERTICAL_CHAR) */

#define GRAPHITI_CONN_VERTICAL_CHAR '|'
#define GRAPHITI_CONN_HORIZONTAL_CHAR '-'
#define GRAPHITI_CONN_HTOV_CHAR ','
#define GRAPHITI_CONN_VTOH_CHAR 0x27 /* ' */
#define GRAPHITI_CONN_CROSS_CHAR '+'

#define GRAPHITI_PORT_TAIL_CHAR '+'

#define GRAPHITI_NO_WRAP GRAPHITI_U32_MAX
#define GRAPHITI_NO_TRACK GRAPHITI_U32_MAX

#define GRAPHITI_BIT_UP 0x1
#define GRAPHITI_BIT_DOWN 0x2
#define GRAPHITI_BIT_LEFT 0x4
#define GRAPHITI_BIT_RIGHT 0x8

#define GRAPHITI_REF_UP 0x1
#define GRAPHITI_REF_DOWN 0x2

#define GRAPHITI_SIDE_INPUT 0
#define GRAPHITI_SIDE_OUTPUT 1

/*************/
/* Internals */

void* graphiti_alloc_zero(u64 sz)
{
    void* ptr = GRAPHITI_MALLOC(sz == 0 ? 1 : sz);

    if(ptr != NULL)
        memset(ptr, 0, sz);

    return ptr;
}

/* String arena, blocks never move so node content pointers stay valid */

typedef struct GraphitiArenaBlock GraphitiArenaBlock;

struct GraphitiArenaBlock
{
    GraphitiArenaBlock* next;
    u64 size;
    u64 capacity;
    char data[];
};

typedef struct {
    GraphitiArenaBlock* head;
} GraphitiArena;

GraphitiArenaBlock* graphiti_arena_new_block(u64 capacity)
{
    GraphitiArenaBlock* block = (GraphitiArenaBlock*)GRAPHITI_MALLOC(sizeof(GraphitiArenaBlock) + capacity);

    if(block == NULL)
    {
        graphiti_err("Error during memory allocation in string arena");
        return NULL;
    } 

    block->next = NULL;
    block->size = 0;
    block->capacity = capacity;

    return block;
}

char* graphiti_arena_push(GraphitiArena* arena, const char* data, u64 sz)
{
    GraphitiArenaBlock* block = arena->head;

    if(block == NULL || (block->size + sz) > block->capacity)
    {
        bool dedicated = sz > (GRAPHITI_ARENA_BLOCK_SIZE / 2);

        GraphitiArenaBlock* new_block = graphiti_arena_new_block(dedicated ? sz :
                                                                             GRAPHITI_MAX(sz, (u64)GRAPHITI_ARENA_BLOCK_SIZE));

        if(new_block == NULL)
            return NULL;

        new_block->next = block;
        arena->head = new_block;

        block = new_block;
    }

    char* ptr = block->data + block->size;

    if(sz > 0)
        memcpy(ptr, data, sz);

    block->size += sz;

    return ptr;
}

void graphiti_arena_release(GraphitiArena* arena)
{
    GraphitiArenaBlock* block = arena->head;

    while(block != NULL)
    {
        GraphitiArenaBlock* next = block->next;
        GRAPHITI_FREE(block);
        block = next;
    }

    arena->head = NULL;
}

/* Graph */

typedef struct {
    const char* content;
    u32 content_sz;

    u32 content_width;
    u32 content_height;

    /* Box on the canvas */
    u32 x;
    u32 y;
    u32 width;
    u32 height;
} GraphitiNode;

typedef struct {
    u32 src;
    u32 dst;
} GraphitiEdge;

/* Layout vertex, the first num_nodes are the real nodes, the rest are dummies */
typedef struct {
    u32 layer;
    u32 order;
    u32 extent;
    u32 layer_extent;
    i64 pos;
} GraphitiVNode;

/* Layout edge between two consecutive layers */
typedef struct {
    u32 src;
    u32 dst;
    u32 edge;
    u32 src_off;
    u32 dst_off;
    u32 track;
} GraphitiVEdge;

/*
 * A back edge leaves its source on the output side, climbs through a lane of dummies
 * spanning the layers from its destination to its source, and enters its destination
 * on the input side. A turn links a node to the end of a lane in the same layer.
 * Back edge b owns turns 2 * b (input side) and 2 * b + 1 (output side)
 */
typedef struct {
    u32 node;
    u32 lane;
    u32 node_off;
    u32 track;
} GraphitiTurn;

typedef struct {
    GraphitiDirection direction;
    u32 x_padding;
    u32 y_padding;

    u32 num_nodes;

    GraphitiVNode* vnodes;
    u32 num_vnodes;

    GraphitiVEdge* vedges;
    u32 num_vedges;

    GraphitiTurn* turns;
    u32 num_turns;

    /* Buckets are 2 * node + side and 2 * layer + side */
    u32* node_turn_offsets;
    u32* node_turn_items;
    u32* layer_turn_offsets;
    u32* layer_turn_items;

    u32* up_offsets;
    u32* up_items;
    u32* down_offsets;
    u32* down_items;

    u32 num_layers;
    u32 max_layer_count;
    u32* layer_offsets;
    u32* layer_items;
    u32* layer_start;
    u32* layer_size;

    /* Channel l is before layer l, the last one is after the last layer */
    u32* channel_size;
    u32* channel_tracks;

    bool* back;

    char* canvas;
    u32 canvas_width;
    u32 canvas_height;

    char* text;
    u64 text_sz;
} GraphitiLayout;

struct GraphitiGraph
{
    GraphitiArena strings;

    GraphitiNode* nodes;
    u32 num_nodes;
    u32 nodes_capacity;

    GraphitiEdge* edges;
    u32 num_edges;
    u32 edges_capacity;

    GraphitiLayout layout;
};

bool graphiti_layout_graph(GraphitiGraph* graph, GraphitiOptions* options);

void graphiti_layout_free(GraphitiLayout* layout);

/*****************************/
/* Public API implementation */

void graphiti_default_options(GraphitiOptions* options)
{
    options->max_width = 100;
    options->x_padding = 1;
    options->y_padding = 1;
    options->x_spacing = 3;
    options->y_spacing = 3;
    options->alignment = GraphitiAlign_Center;
    options->direction = GraphitiDirection_TopDown;
}

GraphitiGraph* graphiti_new_graph(void)
{
    GraphitiGraph* graph = (GraphitiGraph*)graphiti_alloc_zero(sizeof(GraphitiGraph));

    if(graph == NULL)
    {
        graphiti_err("Cannot allocate memory for graph\n");
        return NULL;
    }

    graph->nodes = (GraphitiNode*)GRAPHITI_MALLOC(GRAPHITI_GRAPH_INITIAL_CAPACITY * sizeof(GraphitiNode));
    graph->edges = (GraphitiEdge*)GRAPHITI_MALLOC(GRAPHITI_GRAPH_INITIAL_CAPACITY * sizeof(GraphitiEdge));

    if(graph->nodes == NULL || graph->edges == NULL)
    {
        graphiti_err("Cannot allocate memory for nodes\n");
        GRAPHITI_FREE(graph->nodes);
        GRAPHITI_FREE(graph->edges);
        GRAPHITI_FREE(graph);
        return NULL;
    }

    graph->nodes_capacity = GRAPHITI_GRAPH_INITIAL_CAPACITY;
    graph->edges_capacity = GRAPHITI_GRAPH_INITIAL_CAPACITY;

    graphiti_dbg("Created new graph (capacity: %u)\n", graph->nodes_capacity);

    return graph;
}

void graphiti_delete_graph(GraphitiGraph* graph)
{
    GRAPHITI_ASSERT(graph != NULL, "graph is NULL");

    graphiti_layout_free(&graph->layout);
    graphiti_arena_release(&graph->strings);

    GRAPHITI_FREE(graph->nodes);
    GRAPHITI_FREE(graph->edges);
    GRAPHITI_FREE(graph);

    graphiti_dbg("Deleted graph\n");
}

GraphitiNodeID graphiti_add_node(GraphitiGraph* graph,
                                 const char* content,
                                 size_t content_sz,
                                 bool copy_content)
{
    GRAPHITI_ASSERT(content_sz < GRAPHITI_U32_MAX, "content is too large");

    if(graph->num_nodes == graph->nodes_capacity)
    {
        u32 new_capacity = (u32)((double)graph->nodes_capacity * GRAPHITI_GOLDEN_RATIO) + 1;

        GraphitiNode* new_nodes = (GraphitiNode*)GRAPHITI_REALLOC(graph->nodes, new_capacity * sizeof(GraphitiNode));

        if(new_nodes == NULL)
        {
            graphiti_err("Cannot reallocate memory to add a new node");
            return GRAPHITI_INVALID_NODE_ID;
        }

        graph->nodes = new_nodes;
        graph->nodes_capacity = new_capacity;
    }

    GraphitiNode* node = &graph->nodes[graph->num_nodes];
    memset(node, 0, sizeof(GraphitiNode));

    if(copy_content)
    {
        node->content = graphiti_arena_push(&graph->strings, content, (u64)content_sz);

        if(node->content == NULL)
        {
            graphiti_err("Cannot allocate memory to copy node content");
            return GRAPHITI_INVALID_NODE_ID;
        }
    }
    else
    {
        node->content = content;
    }

    node->content_sz = (u32)content_sz;

    graphiti_dbg("Added new node (id: %u, content_sz: %u)\n",
                 graph->num_nodes,
                 node->content_sz);

    return (GraphitiNodeID)graph->num_nodes++;
}

bool graphiti_connect_nodes(GraphitiGraph* graph,
                            GraphitiNodeID out,
                            GraphitiNodeID in)
{
    if(out >= graph->num_nodes || in >= graph->num_nodes)
    {
        GRAPHITI_ASSERT(0, "invalid node id");
        return false;
    }

    if(graph->num_edges == graph->edges_capacity)
    {
        u32 new_capacity = (u32)((double)graph->edges_capacity * GRAPHITI_GOLDEN_RATIO) + 1;

        GraphitiEdge* new_edges = (GraphitiEdge*)GRAPHITI_REALLOC(graph->edges, new_capacity * sizeof(GraphitiEdge));

        if(new_edges == NULL)
        {
            graphiti_err("Cannot reallocate memory to add a new edge");
            return false;
        }

        graph->edges = new_edges;
        graph->edges_capacity = new_capacity;
    }

    graph->edges[graph->num_edges].src = (u32)out;
    graph->edges[graph->num_edges].dst = (u32)in;
    graph->num_edges++;

    graphiti_dbg("Connected nodes: %llu -> %llu\n", out, in);

    return true;
}

const char* graphiti_render_graph(GraphitiGraph* graph,
                                  GraphitiOptions* options,
                                  size_t* sz)
{
    GRAPHITI_ASSERT(graph != NULL, "graph is NULL");

    if(sz != NULL)
        *sz = 0;

    if(!graphiti_layout_graph(graph, options))
        return NULL;

    GraphitiLayout* layout = &graph->layout;

    layout->text = (char*)GRAPHITI_MALLOC((u64)(layout->canvas_width + 1) * layout->canvas_height + 1);

    if(layout->text == NULL)
    {
        graphiti_err("Cannot allocate memory for graph text\n");
        return NULL;
    }

    char* text = layout->text;

    for(u32 y = 0; y < layout->canvas_height; y++)
    {
        const char* row = layout->canvas + (u64)y * layout->canvas_width;
        u32 width = layout->canvas_width;

        while(width > 0 && row[width - 1] == ' ')
            width--;

        memcpy(text, row, width);
        text += width;
        *text++ = '\n';
    }

    *text = '\0';

    layout->text_sz = (u64)(text - layout->text);

    if(sz != NULL)
        *sz = (size_t)layout->text_sz;

    return layout->text;
}

void graphiti_print_graph(GraphitiGraph* graph,
                          GraphitiOptions* options)
{
    size_t sz;
    const char* text = graphiti_render_graph(graph, options, &sz);

    if(text != NULL)
    {
        fwrite(text, 1, sz, stdout);
        fflush(stdout);
    }
}

/*****************************/
/* Internals implementations */

void graphiti_csr_build(u32 num_buckets,
                        u32 num_items,
                        const u32* keys,
                        u32* offsets,
                        u32* items)
{
    memset(offsets, 0, ((u64)num_buckets + 1) * sizeof(u32));

    for(u32 i = 0; i < num_items; i++)
        if(keys[i] != GRAPHITI_U32_MAX)
            offsets[keys[i] + 1]++;

    for(u32 b = 0; b < num_buckets; b++)
        offsets[b + 1] += offsets[b];

    for(u32 i = 0; i < num_items; i++)
        if(keys[i] != GRAPHITI_U32_MAX)
            items[offsets[keys[i]]++] = i;

    for(u32 b = num_buckets; b > 0; b--)
        offsets[b] = offsets[b - 1];

    offsets[0] = 0;
}

bool graphiti_content_next_line(const char* content,
                                u32 content_sz,
                                u32 wrap,
                                u32* cursor,
                                u32* line_start,
                                u32* line_sz)
{
    u32 i = *cursor;

    if(i > content_sz)
        return false;

    u32 n = 0;

    while(i + n < content_sz && content[i + n] != '\n' && n < wrap)
        n++;

    *line_start = i;
    *line_sz = n;

    i += n;

    if(i < content_sz && content[i] == '\n')
        i++;

    *cursor = i >= content_sz ? content_sz + 1 : i;

    return true;
}

void graphiti_node_measure(GraphitiNode* node, u32 wrap)
{
    u32 cursor = 0;
    u32 start;
    u32 sz;

    node->content_width = 0;
    node->content_height = 0;

    while(graphiti_content_next_line(node->content, node->content_sz, wrap, &cursor, &start, &sz))
    {
        node->content_width = GRAPHITI_MAX(node->content_width, sz);
        node->content_height++;
    }
}

void graphiti_layout_free(GraphitiLayout* layout)
{
    GRAPHITI_FREE(layout->vnodes);
    GRAPHITI_FREE(layout->vedges);
    GRAPHITI_FREE(layout->turns);
    GRAPHITI_FREE(layout->node_turn_offsets);
    GRAPHITI_FREE(layout->node_turn_items);
    GRAPHITI_FREE(layout->layer_turn_offsets);
    GRAPHITI_FREE(layout->layer_turn_items);
    GRAPHITI_FREE(layout->up_offsets);
    GRAPHITI_FREE(layout->up_items);
    GRAPHITI_FREE(layout->down_offsets);
    GRAPHITI_FREE(layout->down_items);
    GRAPHITI_FREE(layout->layer_offsets);
    GRAPHITI_FREE(layout->layer_items);
    GRAPHITI_FREE(layout->layer_start);
    GRAPHITI_FREE(layout->layer_size);
    GRAPHITI_FREE(layout->channel_size);
    GRAPHITI_FREE(layout->channel_tracks);
    GRAPHITI_FREE(layout->back);
    GRAPHITI_FREE(layout->canvas);
    GRAPHITI_FREE(layout->text);

    memset(layout, 0, sizeof(GraphitiLayout));
}

/*
 * Edges inside a strongly connected component that point backward in the
 * BFS discovery order (from the sources) are back edges, as well as self loops.
 * The remaining edges are acyclic by construction, and edges that are not part
 * of a cycle are never back edges.
 */
bool graphiti_layout_remove_cycles(GraphitiGraph* graph, bool* back)
{
    u32 n = graph->num_nodes;
    u32 m = graph->num_edges;

    u32* keys = (u32*)graphiti_alloc_zero((u64)m * sizeof(u32));
    u32* offsets = (u32*)graphiti_alloc_zero(((u64)n + 1) * sizeof(u32));
    u32* items = (u32*)graphiti_alloc_zero((u64)m * sizeof(u32));
    u32* indegree = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    u32* discovery = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    u32* queue = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    u32* index = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    u32* low = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    u32* scc = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    u32* scc_stack = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    u32* call_nodes = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    u32* call_cursors = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    bool* on_stack = (bool*)graphiti_alloc_zero((u64)n * sizeof(bool));

    bool success = keys != NULL &&
                   offsets != NULL &&
                   items != NULL &&
                   indegree != NULL &&
                   discovery != NULL&&
                   queue != NULL &&
                   index != NULL &&
                   low != NULL &&
                   scc != NULL &&
                   scc_stack != NULL &&
                   call_nodes != NULL &&
                   call_cursors != NULL &&
                   on_stack != NULL;

    if(success)
    {
        for(u32 e = 0; e < m; e++)
        {
            GraphitiEdge* edge = &graph->edges[e];

            if(edge->src == edge->dst)
            {
                keys[e] = GRAPHITI_U32_MAX;
            }
            else
            {
                keys[e] = edge->src;
                indegree[edge->dst]++;
            }
        }

        graphiti_csr_build(n, m, keys, offsets, items);

        for(u32 v = 0; v < n; v++)
        {
            discovery[v] = GRAPHITI_U32_MAX;
            index[v] = GRAPHITI_U32_MAX;
        }

        u32 discovered = 0;

        for(u32 pass = 0; pass < 2; pass++)
        {
            for(u32 root = 0; root < n; root++)
            {
                if(discovery[root] != GRAPHITI_U32_MAX || (pass == 0 && indegree[root] != 0))
                    continue;

                u32 head = 0;
                u32 tail = 0;

                discovery[root] = discovered++;
                queue[tail++] = root;

                while(head < tail)
                {
                    u32 v = queue[head++];

                    for(u32 i = offsets[v]; i < offsets[v + 1]; i++)
                    {
                        u32 w = graph->edges[items[i]].dst;

                        if(discovery[w] == GRAPHITI_U32_MAX)
                        {
                            discovery[w] = discovered++;
                            queue[tail++] = w;
                        }
                    }
                }
            }
        }

        u32 counter = 0;
        u32 num_sccs = 0;
        u32 scc_sp = 0;

        for(u32 root = 0; root < n; root++)
        {
            if(index[root] != GRAPHITI_U32_MAX)
                continue;

            u32 call_sp = 0;

            index[root] = low[root] = counter++;
            scc_stack[scc_sp++] = root;
            on_stack[root] = true;
            call_nodes[call_sp] = root;
            call_cursors[call_sp] = offsets[root];
            call_sp++;

            while(call_sp > 0)
            {
                u32 v = call_nodes[call_sp - 1];

                if(call_cursors[call_sp - 1] < offsets[v + 1])
                {
                    u32 w = graph->edges[items[call_cursors[call_sp - 1]++]].dst;

                    if(index[w] == GRAPHITI_U32_MAX)
                    {
                        index[w] = low[w] = counter++;
                        scc_stack[scc_sp++] = w;
                        on_stack[w] = true;
                        call_nodes[call_sp] = w;
                        call_cursors[call_sp] = offsets[w];
                        call_sp++;
                    }
                    else if(on_stack[w])
                    {
                        low[v] = GRAPHITI_MIN(low[v], index[w]);
                    }
                }
                else
                {
                    if(low[v] == index[v])
                    {
                        u32 w;

                        do
                        {
                            w = scc_stack[--scc_sp];
                            on_stack[w] = false;
                            scc[w] = num_sccs;
                        }
                        while(w != v);

                        num_sccs++;
                    }

                    call_sp--;

                    if(call_sp > 0)
                    {
                        u32 parent = call_nodes[call_sp - 1];
                        low[parent] = GRAPHITI_MIN(low[parent], low[v]);
                    }
                }
            }
        }

        for(u32 e = 0; e < m; e++)
        {
            GraphitiEdge* edge = &graph->edges[e];

            back[e] = scc[edge->src] == scc[edge->dst] &&
                      discovery[edge->dst] <= discovery[edge->src];
        }
    }

    GRAPHITI_FREE(keys);
    GRAPHITI_FREE(offsets);
    GRAPHITI_FREE(items);
    GRAPHITI_FREE(indegree);
    GRAPHITI_FREE(discovery);
    GRAPHITI_FREE(queue);
    GRAPHITI_FREE(index);
    GRAPHITI_FREE(low);
    GRAPHITI_FREE(scc);
    GRAPHITI_FREE(scc_stack);
    GRAPHITI_FREE(call_nodes);
    GRAPHITI_FREE(call_cursors);
    GRAPHITI_FREE(on_stack);

    return success;
}

bool graphiti_layout_assign_layers(GraphitiGraph* graph,
                                   const bool* back,
                                   u32* layers,
                                   u32* num_layers)
{
    u32 n = graph->num_nodes;
    u32 m = graph->num_edges;

    u32* keys = (u32*)graphiti_alloc_zero((u64)m * sizeof(u32));
    u32* targets = (u32*)graphiti_alloc_zero((u64)m * sizeof(u32));
    u32* offsets = (u32*)graphiti_alloc_zero(((u64)n + 1) * sizeof(u32));
    u32* items = (u32*)graphiti_alloc_zero((u64)m * sizeof(u32));
    u32* indegree = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    u32* queue = (u32*)graphiti_alloc_zero((u64)n * sizeof(u32));
    bool* has_pred = (bool*)graphiti_alloc_zero((u64)n * sizeof(bool));

    bool success = keys != NULL &&
                   targets != NULL &&
                   offsets != NULL &&
                   items != NULL &&
                   indegree != NULL &&
                   queue != NULL &&
                   has_pred != NULL;

    if(success)
    {
        for(u32 e = 0; e < m; e++)
        {
            GraphitiEdge* edge = &graph->edges[e];

            if(edge->src == edge->dst)
            {
                keys[e] = GRAPHITI_U32_MAX;
                continue;
            }

            keys[e] = back[e] ? edge->dst : edge->src;
            targets[e] = back[e] ? edge->src : edge->dst;
            indegree[targets[e]]++;
            has_pred[targets[e]] = true;
        }

        graphiti_csr_build(n, m, keys, offsets, items);

        u32 head = 0;
        u32 tail = 0;

        for(u32 v = 0; v < n; v++)
        {
            layers[v] = 0;

            if(indegree[v] == 0)
                queue[tail++] = v;
        }

        while(head < tail)
        {
            u32 v = queue[head++];

            for(u32 i = offsets[v]; i < offsets[v + 1]; i++)
            {
                u32 w = targets[items[i]];

                layers[w] = GRAPHITI_MAX(layers[w], layers[v] + 1);

                if(--indegree[w] == 0)
                    queue[tail++] = w;
            }
        }

        if(tail != n)
        {
            graphiti_err("Error while layering nodes, cycle removal failed\n");
            success = false;
        }
        else
        {
            for(u32 v = 0; v < n; v++)
            {
                if(has_pred[v] || offsets[v] == offsets[v + 1])
                    continue;

                u32 min_child = GRAPHITI_U32_MAX;

                for(u32 i = offsets[v]; i < offsets[v + 1]; i++)
                    min_child = GRAPHITI_MIN(min_child, layers[targets[items[i]]]);

                layers[v] = min_child - 1;
            }

            u32 min_layer = GRAPHITI_U32_MAX;
            u32 max_layer = 0;

            for(u32 v = 0; v < n; v++)
                min_layer = GRAPHITI_MIN(min_layer, layers[v]);

            for(u32 v = 0; v < n; v++)
            {
                layers[v] -= min_layer;
                max_layer = GRAPHITI_MAX(max_layer, layers[v]);
            }

            *num_layers = max_layer + 1;
        }
    }

    GRAPHITI_FREE(keys);
    GRAPHITI_FREE(targets);
    GRAPHITI_FREE(offsets);
    GRAPHITI_FREE(items);
    GRAPHITI_FREE(indegree);
    GRAPHITI_FREE(queue);
    GRAPHITI_FREE(has_pred);

    return success;
}

bool graphiti_layout_build(GraphitiGraph* graph,
                           const u32* layers,
                           u32 num_layers)
{
    GraphitiLayout* layout = &graph->layout;

    u32 n = graph->num_nodes;
    u32 m = graph->num_edges;

    u32 num_vnodes = n;
    u32 num_vedges = 0;
    u32 num_turns = 0;

    for(u32 e = 0; e < m; e++)
    {
        GraphitiEdge* edge = &graph->edges[e];

        if(layout->back[e])
        {
            u32 span = layers[edge->src] - layers[edge->dst];

            num_vnodes += span + 1;
            num_vedges += span;
            num_turns += 2;
        }
        else
        {
            u32 span = layers[edge->dst] - layers[edge->src];

            num_vnodes += span - 1;
            num_vedges += span;
        }
    }

    layout->num_vnodes = num_vnodes;
    layout->num_vedges = num_vedges;
    layout->num_turns = num_turns;
    layout->num_layers = num_layers;

    layout->vnodes = (GraphitiVNode*)graphiti_alloc_zero((u64)num_vnodes * sizeof(GraphitiVNode));
    layout->vedges = (GraphitiVEdge*)graphiti_alloc_zero((u64)num_vedges * sizeof(GraphitiVEdge));
    layout->turns = (GraphitiTurn*)graphiti_alloc_zero((u64)num_turns * sizeof(GraphitiTurn));
    layout->node_turn_offsets = (u32*)graphiti_alloc_zero((2 * (u64)n + 1) * sizeof(u32));
    layout->node_turn_items = (u32*)graphiti_alloc_zero((u64)num_turns * sizeof(u32));
    layout->layer_turn_offsets = (u32*)graphiti_alloc_zero((2 * (u64)num_layers + 1) * sizeof(u32));
    layout->layer_turn_items = (u32*)graphiti_alloc_zero((u64)num_turns * sizeof(u32));
    layout->up_offsets = (u32*)graphiti_alloc_zero(((u64)num_vnodes + 1) * sizeof(u32));
    layout->up_items = (u32*)graphiti_alloc_zero((u64)num_vedges * sizeof(u32));
    layout->down_offsets = (u32*)graphiti_alloc_zero(((u64)num_vnodes + 1) * sizeof(u32));
    layout->down_items = (u32*)graphiti_alloc_zero((u64)num_vedges * sizeof(u32));
    layout->layer_offsets = (u32*)graphiti_alloc_zero(((u64)num_layers + 1) * sizeof(u32));
    layout->layer_items = (u32*)graphiti_alloc_zero((u64)num_vnodes * sizeof(u32));
    layout->layer_start = (u32*)graphiti_alloc_zero((u64)num_layers * sizeof(u32));
    layout->layer_size = (u32*)graphiti_alloc_zero((u64)num_layers * sizeof(u32));
    layout->channel_size = (u32*)graphiti_alloc_zero(((u64)num_layers + 1) * sizeof(u32));
    layout->channel_tracks = (u32*)graphiti_alloc_zero(((u64)num_layers + 1) * sizeof(u32));

    u32* keys = (u32*)graphiti_alloc_zero((u64)GRAPHITI_MAX(num_vedges, num_turns) * sizeof(u32));
    u32* fill = (u32*)graphiti_alloc_zero((u64)num_layers * sizeof(u32));
    u32* stack_nodes = (u32*)graphiti_alloc_zero((u64)num_vnodes * sizeof(u32));
    u32* stack_cursors = (u32*)graphiti_alloc_zero((u64)num_vnodes * sizeof(u32));
    bool* visited = (bool*)graphiti_alloc_zero((u64)num_vnodes * sizeof(bool));

    bool success = layout->vnodes != NULL && layout->vedges != NULL &&
                   layout->turns != NULL &&
                   layout->node_turn_offsets != NULL && layout->node_turn_items != NULL &&
                   layout->layer_turn_offsets != NULL && layout->layer_turn_items != NULL &&
                   layout->up_offsets != NULL && layout->up_items != NULL &&
                   layout->down_offsets != NULL && layout->down_items != NULL &&
                   layout->layer_offsets != NULL && layout->layer_items != NULL &&
                   layout->layer_start != NULL && layout->layer_size != NULL &&
                   layout->channel_size != NULL && layout->channel_tracks != NULL &&
                   keys != NULL && fill != NULL && stack_nodes != NULL &&
                   stack_cursors != NULL && visited != NULL;

    if(success)
    {
        for(u32 v = 0; v < n; v++)
            layout->vnodes[v].layer = layers[v];

        u32 nv = n;
        u32 ne = 0;
        u32 nt = 0;

        for(u32 e = 0; e < m; e++)
        {
            GraphitiEdge* edge = &graph->edges[e];

            if(layout->back[e])
            {
                layout->turns[nt].node = edge->dst;
                layout->turns[nt].lane = nv;
                nt++;

                for(u32 l = layers[edge->dst]; l <= layers[edge->src]; l++)
                {
                    layout->vnodes[nv].layer = l;

                    if(l > layers[edge->dst])
                    {
                        layout->vedges[ne].src = nv - 1;
                        layout->vedges[ne].dst = nv;
                        layout->vedges[ne].edge = e;
                        ne++;
                    }

                    nv++;
                }

                layout->turns[nt].node = edge->src;
                layout->turns[nt].lane = nv - 1;
                nt++;

                continue;
            }

            u32 prev = edge->src;

            for(u32 l = layers[edge->src] + 1; l < layers[edge->dst]; l++)
            {
                layout->vnodes[nv].layer = l;
                layout->vedges[ne].src = prev;
                layout->vedges[ne].dst = nv;
                layout->vedges[ne].edge = e;
                prev = nv++;
                ne++;
            }

            layout->vedges[ne].src = prev;
            layout->vedges[ne].dst = edge->dst;
            layout->vedges[ne].edge = e;
            ne++;
        }

        for(u32 e = 0; e < num_vedges; e++)
            keys[e] = layout->vedges[e].dst;

        graphiti_csr_build(num_vnodes, num_vedges, keys, layout->up_offsets, layout->up_items);

        for(u32 e = 0; e < num_vedges; e++)
            keys[e] = layout->vedges[e].src;

        graphiti_csr_build(num_vnodes, num_vedges, keys, layout->down_offsets, layout->down_items);

        for(u32 t = 0; t < num_turns; t++)
            keys[t] = 2 * layout->turns[t].node + (t & 1);

        graphiti_csr_build(2 * n, num_turns, keys, layout->node_turn_offsets, layout->node_turn_items);

        for(u32 t = 0; t < num_turns; t++)
            keys[t] = 2 * layers[layout->turns[t].node] + (t & 1);

        graphiti_csr_build(2 * num_layers, num_turns, keys, layout->layer_turn_offsets, layout->layer_turn_items);

        for(u32 v = 0; v < num_vnodes; v++)
            layout->layer_offsets[layout->vnodes[v].layer + 1]++;

        for(u32 l = 0; l < num_layers; l++)
        {
            layout->max_layer_count = GRAPHITI_MAX(layout->max_layer_count, layout->layer_offsets[l + 1]);
            layout->layer_offsets[l + 1] += layout->layer_offsets[l];
            fill[l] = layout->layer_offsets[l];
        }

        /* Initial ordering follows a DFS from the roots, lanes come right after the subtree they loop on */
        for(u32 pass = 0; pass < 2; pass++)
        {
            for(u32 root = 0; root < num_vnodes; root++)
            {
                if(visited[root] || (pass == 0 && layout->up_offsets[root] != layout->up_offsets[root + 1]))
                    continue;

                u32 sp = 0;
                stack_nodes[sp] = root;
                stack_cursors[sp] = layout->down_offsets[root];
                sp++;
                visited[root] = true;
                layout->layer_items[fill[layout->vnodes[root].layer]++] = root;

                while(sp > 0)
                {
                    u32 v = stack_nodes[sp - 1];

                    if(stack_cursors[sp - 1] < layout->down_offsets[v + 1])
                    {
                        u32 w = layout->vedges[layout->down_items[stack_cursors[sp - 1]++]].dst;

                        if(!visited[w])
                        {
                            visited[w] = true;
                            layout->layer_items[fill[layout->vnodes[w].layer]++] = w;
                            stack_nodes[sp] = w;
                            stack_cursors[sp] = layout->down_offsets[w];
                            sp++;
                        }
                    }
                    else
                    {
                        sp--;

                        if(v >= n)
                            continue;

                        u32 side = 2 * v + GRAPHITI_SIDE_INPUT;

                        for(u32 i = layout->node_turn_offsets[side]; i < layout->node_turn_offsets[side + 1]; i++)
                        {
                            u32 t = layout->node_turn_items[i];

                            for(u32 w = layout->turns[t].lane; w <= layout->turns[t + 1].lane; w++)
                            {
                                visited[w] = true;
                                layout->layer_items[fill[layout->vnodes[w].layer]++] = w;
                            }
                        }
                    }
                }
            }
        }

        for(u32 l = 0; l < num_layers; l++)
            for(u32 i = layout->layer_offsets[l]; i < layout->layer_offsets[l + 1]; i++)
                layout->vnodes[layout->layer_items[i]].order = i - layout->layer_offsets[l];
    }

    GRAPHITI_FREE(keys);
    GRAPHITI_FREE(fill);
    GRAPHITI_FREE(stack_nodes);
    GRAPHITI_FREE(stack_cursors);
    GRAPHITI_FREE(visited);

    return success;
}

/* Crossing reduction */

typedef struct {
    double key;
    u32 tie;
    u32 vnode;
} GraphitiOrderItem;

int graphiti_order_item_cmp(const void* lhs, const void* rhs)
{
    const GraphitiOrderItem* a = (const GraphitiOrderItem*)lhs;
    const GraphitiOrderItem* b = (const GraphitiOrderItem*)rhs;

    if(a->key != b->key)
        return a->key < b->key ? -1 : 1;

    return a->tie < b->tie ? -1 : (a->tie > b->tie ? 1 : 0);
}

int graphiti_u64_cmp(const void* lhs, const void* rhs)
{
    u64 a = *(const u64*)lhs;
    u64 b = *(const u64*)rhs;

    return a < b ? -1 : (a > b ? 1 : 0);
}

u64 graphiti_layout_count_crossings(GraphitiLayout* layout, u32 layer, u64* keys, u64* tree)
{
    u32 k = 0;

    for(u32 i = layout->layer_offsets[layer]; i < layout->layer_offsets[layer + 1]; i++)
    {
        u32 v = layout->layer_items[i];

        for(u32 j = layout->down_offsets[v]; j < layout->down_offsets[v + 1]; j++)
        {
            GraphitiVEdge* vedge = &layout->vedges[layout->down_items[j]];
            keys[k++] = ((u64)layout->vnodes[v].order << 32) | (u64)layout->vnodes[vedge->dst].order;
        }
    }

    if(k < 2)
        return 0;

    qsort(keys, k, sizeof(u64), graphiti_u64_cmp);

    u32 count = layout->layer_offsets[layer + 2] - layout->layer_offsets[layer + 1];
    u32 first = 1;

    while(first < count)
        first <<= 1;

    memset(tree, 0, (2 * (u64)first - 1) * sizeof(u64));
    first -= 1;

    u64 crossings = 0;

    for(u32 i = 0; i < k; i++)
    {
        u32 idx = (u32)(keys[i] & 0xffffffffull) + first;
        tree[idx]++;

        while(idx > 0)
        {
            if(idx % 2)
                crossings += tree[idx + 1];

            idx = (idx - 1) / 2;
            tree[idx]++;
        }
    }

    return crossings;
}

u64 graphiti_layout_count_turn_crossings(GraphitiLayout* layout, u32 layer, u32 side, u64* degrees)
{
    u32 begin = layout->layer_turn_offsets[2 * layer + side];
    u32 end = layout->layer_turn_offsets[2 * layer + side + 1];

    if(begin == end)
        return 0;

    const u32* offsets = side == GRAPHITI_SIDE_INPUT ? layout->up_offsets : layout->down_offsets;
    u32 first = layout->layer_offsets[layer];
    u32 count = layout->layer_offsets[layer + 1] - first;

    degrees[0] = 0;

    for(u32 i = 0; i < count; i++)
    {
        u32 v = layout->layer_items[first + i];
        degrees[i + 1] = degrees[i] + offsets[v + 1] - offsets[v];
    }

    u64 crossings = 0;

    for(u32 i = begin; i < end; i++)
    {
        GraphitiTurn* turn = &layout->turns[layout->layer_turn_items[i]];
        u32 a = layout->vnodes[turn->node].order;
        u32 b = layout->vnodes[turn->lane].order;
        u32 lo = GRAPHITI_MIN(a, b);
        u32 hi = GRAPHITI_MAX(a, b);

        crossings += degrees[hi] - degrees[lo + 1];

        for(u32 j = begin; j < end; j++)
        {
            GraphitiTurn* other = &layout->turns[layout->layer_turn_items[j]];
            u32 c = layout->vnodes[other->node].order;
            u32 d = layout->vnodes[other->lane].order;
            u32 other_lo = GRAPHITI_MIN(c, d);
            u32 other_hi = GRAPHITI_MAX(c, d);

            crossings += lo < other_lo && other_lo < hi && hi < other_hi;
        }
    }

    return crossings;
}

u64 graphiti_layout_total_crossings(GraphitiLayout* layout, u64* keys, u64* tree)
{
    u64 total = 0;

    for(u32 l = 0; l + 1 < layout->num_layers; l++)
        total += graphiti_layout_count_crossings(layout, l, keys, tree);

    for(u32 l = 0; l < layout->num_layers && layout->num_turns > 0; l++)
    {
        total += graphiti_layout_count_turn_crossings(layout, l, GRAPHITI_SIDE_INPUT, tree);
        total += graphiti_layout_count_turn_crossings(layout, l, GRAPHITI_SIDE_OUTPUT, tree);
    }

    return total;
}

void graphiti_layout_sort_layer(GraphitiLayout* layout, u32 layer, u32 ref, GraphitiOrderItem* items)
{
    u32 begin = layout->layer_offsets[layer];
    u32 count = layout->layer_offsets[layer + 1] - begin;

    for(u32 i = 0; i < count; i++)
    {
        u32 v = layout->layer_items[begin + i];
        double sum = 0.0;
        u32 num = 0;

        if(ref == GRAPHITI_REF_UP)
        {
            for(u32 j = layout->up_offsets[v]; j < layout->up_offsets[v + 1]; j++, num++)
                sum += (double)layout->vnodes[layout->vedges[layout->up_items[j]].src].order;
        }
        else
        {
            for(u32 j = layout->down_offsets[v]; j < layout->down_offsets[v + 1]; j++, num++)
                sum += (double)layout->vnodes[layout->vedges[layout->down_items[j]].dst].order;
        }

        items[i].key = num > 0 ? sum / (double)num : (double)i;
        items[i].tie = i;
        items[i].vnode = v;
    }

    const u32* offsets = ref == GRAPHITI_REF_UP ? layout->up_offsets : layout->down_offsets;

    for(u32 i = layout->layer_turn_offsets[2 * layer]; i < layout->layer_turn_offsets[2 * layer + 2]; i++)
    {
        GraphitiTurn* turn = &layout->turns[layout->layer_turn_items[i]];
        GraphitiOrderItem* lane = &items[layout->vnodes[turn->lane].order];
        double node_key = items[layout->vnodes[turn->node].order].key;
        bool linked = offsets[turn->lane] != offsets[turn->lane + 1];

        lane->key = linked ? (lane->key + node_key) * 0.5 : node_key;
    }

    qsort(items, count, sizeof(GraphitiOrderItem), graphiti_order_item_cmp);

    for(u32 i = 0; i < count; i++)
    {
        layout->layer_items[begin + i] = items[i].vnode;
        layout->vnodes[items[i].vnode].order = i;
    }
}

bool graphiti_layout_order(GraphitiLayout* layout)
{
    u32 tree_sz = 1;

    while(tree_sz < layout->max_layer_count)
        tree_sz <<= 1;

    GraphitiOrderItem* items = (GraphitiOrderItem*)graphiti_alloc_zero((u64)layout->max_layer_count * sizeof(GraphitiOrderItem));
    u64* keys = (u64*)graphiti_alloc_zero((u64)layout->num_vedges * sizeof(u64));
    u64* tree = (u64*)graphiti_alloc_zero(2 * (u64)tree_sz * sizeof(u64));
    u32* best = (u32*)graphiti_alloc_zero((u64)layout->num_vnodes * sizeof(u32));

    bool success = items != NULL && keys != NULL && tree != NULL && best != NULL;

    if(success)
    {
        u64 best_crossings = graphiti_layout_total_crossings(layout, keys, tree);
        memcpy(best, layout->layer_items, (u64)layout->num_vnodes * sizeof(u32));

        for(u32 it = 0; it < GRAPHITI_ORDERING_ITERATIONS && best_crossings > 0; it++)
        {
            if(it % 2 == 0)
            {
                for(u32 l = 1; l < layout->num_layers; l++)
                    graphiti_layout_sort_layer(layout, l, GRAPHITI_REF_UP, items);
            }
            else
            {
                for(u32 l = layout->num_layers - 1; l > 0; l--)
                    graphiti_layout_sort_layer(layout, l - 1, GRAPHITI_REF_DOWN, items);
            }

            u64 crossings = graphiti_layout_total_crossings(layout, keys, tree);

            if(crossings < best_crossings)
            {
                best_crossings = crossings;
                memcpy(best, layout->layer_items, (u64)layout->num_vnodes * sizeof(u32));
            }
        }

        memcpy(layout->layer_items, best, (u64)layout->num_vnodes * sizeof(u32));

        for(u32 l = 0; l < layout->num_layers; l++)
            for(u32 i = layout->layer_offsets[l]; i < layout->layer_offsets[l + 1]; i++)
                layout->vnodes[layout->layer_items[i]].order = i - layout->layer_offsets[l];

        graphiti_dbg("Crossings after ordering: %llu\n", best_crossings);
    }

    GRAPHITI_FREE(items);
    GRAPHITI_FREE(keys);
    GRAPHITI_FREE(tree);
    GRAPHITI_FREE(best);

    return success;
}

/* Node sizes and ports */

u32 graphiti_port_offset(u32 extent, u32 num_ports, u32 port)
{
    u32 inner = extent - 2;
    u32 used = 2 * num_ports - 1;

    return 1 + (inner - used) / 2 + 2 * port;
}

void graphiti_sort_vedges(GraphitiLayout* layout, u32* items, u32 count, bool by_dst)
{
    for(u32 i = 1; i < count; i++)
    {
        u32 current = items[i];
        GraphitiVEdge* ce = &layout->vedges[current];
        u64 ck = ((u64)layout->vnodes[by_dst ? ce->dst : ce->src].order << 32) | ce->edge;
        u32 j = i;

        while(j > 0)
        {
            GraphitiVEdge* pe = &layout->vedges[items[j - 1]];
            u64 pk = ((u64)layout->vnodes[by_dst ? pe->dst : pe->src].order << 32) | pe->edge;

            if(pk <= ck)
                break;

            items[j] = items[j - 1];
            j--;
        }

        items[j] = current;
    }
}

/* Farthest lanes get the innermost ports so turns are nested, returns the number of turns going to the left */
u32 graphiti_sort_turns(GraphitiLayout* layout, u32 node, u32 side, u32* num_turns)
{
    u32* items = layout->node_turn_items + layout->node_turn_offsets[2 * node + side];
    u32 count = layout->node_turn_offsets[2 * node + side + 1] - layout->node_turn_offsets[2 * node + side];
    u32 num_left = 0;

    for(u32 i = 0; i < count; i++)
    {
        u32 current = items[i];
        u32 order = layout->vnodes[layout->turns[current].lane].order;
        u32 j = i;

        for(; j > 0 && layout->vnodes[layout->turns[items[j - 1]].lane].order < order; j--)
            items[j] = items[j - 1];

        items[j] = current;
        num_left += order < layout->vnodes[node].order;
    }

    *num_turns = count;

    return num_left;
}

void graphiti_layout_turn_ports(GraphitiLayout* layout,
                                u32 node,
                                u32 side,
                                u32 ports_side,
                                u32 num_edges,
                                u32 num_turns,
                                u32 num_left)
{
    u32* items = layout->node_turn_items + layout->node_turn_offsets[2 * node + side];
    u32 num_right = num_turns - num_left;

    for(u32 i = 0; i < num_turns; i++)
    {
        u32 port = i < num_right ? num_left + num_edges + i : i - num_right;
        layout->turns[items[i]].node_off = graphiti_port_offset(ports_side, num_edges + num_turns, port);
    }
}

void graphiti_layout_sizes(GraphitiGraph* graph)
{
    GraphitiLayout* layout = &graph->layout;
    bool top_down = layout->direction == GraphitiDirection_TopDown;

    for(u32 v = 0; v < layout->num_vnodes; v++)
    {
        GraphitiVNode* vnode = &layout->vnodes[v];

        if(v >= layout->num_nodes)
        {
            vnode->extent = 1;
            vnode->layer_extent = 0;
            continue;
        }

        GraphitiNode* node = &graph->nodes[v];

        u32* ups = layout->up_items + layout->up_offsets[v];
        u32 num_ups = layout->up_offsets[v + 1] - layout->up_offsets[v];
        u32* downs = layout->down_items + layout->down_offsets[v];
        u32 num_downs = layout->down_offsets[v + 1] - layout->down_offsets[v];
        u32 up_turns;
        u32 down_turns;
        u32 up_left = graphiti_sort_turns(layout, v, GRAPHITI_SIDE_INPUT, &up_turns);
        u32 down_left = graphiti_sort_turns(layout, v, GRAPHITI_SIDE_OUTPUT, &down_turns);
        u32 ports_extent = 2 * GRAPHITI_MAX(num_ups + up_turns, num_downs + down_turns) + 1;

        node->width = GRAPHITI_MAX(node->content_width + 2, 3);
        node->height = GRAPHITI_MAX(node->content_height + 2, 3);

        if(top_down)
        {
            node->width = GRAPHITI_MAX(node->width, ports_extent);
            vnode->extent = node->width;
            vnode->layer_extent = node->height;
        }
        else
        {
            node->height = GRAPHITI_MAX(node->height, ports_extent);
            vnode->extent = node->height;
            vnode->layer_extent = node->width;
        }

        u32 ports_side = top_down ? node->width : node->height;

        graphiti_sort_vedges(layout, downs, num_downs, true);
        graphiti_sort_vedges(layout, ups, num_ups, false);

        for(u32 i = 0; i < num_downs; i++)
            layout->vedges[downs[i]].src_off = graphiti_port_offset(ports_side, num_downs + down_turns, down_left + i);

        for(u32 i = 0; i < num_ups; i++)
            layout->vedges[ups[i]].dst_off = graphiti_port_offset(ports_side, num_ups + up_turns, up_left + i);

        graphiti_layout_turn_ports(layout, v, GRAPHITI_SIDE_INPUT, ports_side, num_ups, up_turns, up_left);
        graphiti_layout_turn_ports(layout, v, GRAPHITI_SIDE_OUTPUT, ports_side, num_downs, down_turns, down_left);
    }
}

/* Coordinate assignment */

double graphiti_vedge_weight(GraphitiLayout* layout, GraphitiVEdge* vedge)
{
    u32 dummies = (u32)(vedge->src >= layout->num_nodes) + (u32)(vedge->dst >= layout->num_nodes);

    return dummies == 2 ? 8.0 : (dummies == 1 ? 2.0 : 1.0);
}

u32 graphiti_layout_gap(GraphitiLayout* layout, u32 lhs, u32 rhs, u32 spacing)
{
    return (lhs >= layout->num_nodes && rhs >= layout->num_nodes) ? 1 : spacing;
}

i64 graphiti_round(double x)
{
    return (i64)(x >= 0.0 ? x + 0.5 : x - 0.5);
}

typedef struct {
    double* target;
    double* weight;
    double* offset;
    double* block_weight;
    double* block_sum;
    u32* block_count;
} GraphitiPlaceScratch;

/*
 * Moves nodes of a layer as close as possible to their neighbours ports while
 * keeping order and spacing (weighted isotonic regression, pool adjacent violators)
 */
void graphiti_layout_place_layer(GraphitiLayout* layout,
                                 u32 layer,
                                 u32 ref,
                                 u32 spacing,
                                 GraphitiPlaceScratch* s)
{
    u32 begin = layout->layer_offsets[layer];
    u32 count = layout->layer_offsets[layer + 1] - begin;
    double offset = 0.0;

    for(u32 i = 0; i < count; i++)
    {
        u32 v = layout->layer_items[begin + i];

        if(i > 0)
        {
            u32 prev = layout->layer_items[begin + i - 1];
            offset += (double)(layout->vnodes[prev].extent + graphiti_layout_gap(layout, prev, v, spacing));
        }

        double sum = 0.0;
        double weight = 0.0;

        if(ref & GRAPHITI_REF_UP)
        {
            for(u32 j = layout->up_offsets[v]; j < layout->up_offsets[v + 1]; j++)
            {
                GraphitiVEdge* vedge = &layout->vedges[layout->up_items[j]];
                double w = graphiti_vedge_weight(layout, vedge);

                sum += w * (double)(layout->vnodes[vedge->src].pos + (i64)vedge->src_off - (i64)vedge->dst_off);
                weight += w;
            }
        }

        if(ref & GRAPHITI_REF_DOWN)
        {
            for(u32 j = layout->down_offsets[v]; j < layout->down_offsets[v + 1]; j++)
            {
                GraphitiVEdge* vedge = &layout->vedges[layout->down_items[j]];
                double w = graphiti_vedge_weight(layout, vedge);

                sum += w * (double)(layout->vnodes[vedge->dst].pos + (i64)vedge->dst_off - (i64)vedge->src_off);
                weight += w;
            }
        }

        if(weight == 0.0)
        {
            sum = (double)layout->vnodes[v].pos * 1e-3;
            weight = 1e-3;
        }

        s->offset[i] = offset;
        s->target[i] = sum / weight - offset;
        s->weight[i] = weight;
    }

    for(u32 i = layout->layer_turn_offsets[2 * layer]; i < layout->layer_turn_offsets[2 * layer + 2]; i++)
    {
        GraphitiTurn* turn = &layout->turns[layout->layer_turn_items[i]];
        u32 node = layout->vnodes[turn->node].order;
        u32 lane = layout->vnodes[turn->lane].order;
        double weight = s->weight[lane] + 1.0;

        s->target[lane] = (s->target[lane] * s->weight[lane] + s->target[node]) / weight;
        s->weight[lane] = weight;
    }

    u32 num_blocks = 0;

    for(u32 i = 0; i < count; i++)
    {
        s->block_weight[num_blocks] = s->weight[i];
        s->block_sum[num_blocks] = s->weight[i] * s->target[i];
        s->block_count[num_blocks] = 1;
        num_blocks++;

        while(num_blocks > 1 &&
              s->block_sum[num_blocks - 2] / s->block_weight[num_blocks - 2] >
              s->block_sum[num_blocks - 1] / s->block_weight[num_blocks - 1])
        {
            s->block_weight[num_blocks - 2] += s->block_weight[num_blocks - 1];
            s->block_sum[num_blocks - 2] += s->block_sum[num_blocks - 1];
            s->block_count[num_blocks - 2] += s->block_count[num_blocks - 1];
            num_blocks--;
        }
    }

    u32 i = 0;

    for(u32 b = 0; b < num_blocks; b++)
    {
        i64 y = graphiti_round(s->block_sum[b] / s->block_weight[b]);

        for(u32 k = 0; k < s->block_count[b]; k++, i++)
            layout->vnodes[layout->layer_items[begin + i]].pos = y + (i64)s->offset[i];
    }
}

bool graphiti_layout_position(GraphitiLayout* layout, u32 spacing)
{
    u64 max_count = layout->max_layer_count;
    double* data = (double*)graphiti_alloc_zero(max_count * 5 * sizeof(double));
    u32* block_count = (u32*)graphiti_alloc_zero(max_count * sizeof(u32));

    if(data == NULL || block_count == NULL)
    {
        GRAPHITI_FREE(data);
        GRAPHITI_FREE(block_count);
        return false;
    }

    GraphitiPlaceScratch scratch;
    scratch.target = data;
    scratch.weight = data + max_count;
    scratch.offset = data + max_count * 2;
    scratch.block_weight = data + max_count * 3;
    scratch.block_sum = data + max_count * 4;
    scratch.block_count = block_count;

    for(u32 l = 0; l < layout->num_layers; l++)
    {
        i64 pos = 0;

        for(u32 i = layout->layer_offsets[l]; i < layout->layer_offsets[l + 1]; i++)
        {
            u32 v = layout->layer_items[i];

            if(i > layout->layer_offsets[l])
                pos += (i64)graphiti_layout_gap(layout, layout->layer_items[i - 1], v, spacing);

            layout->vnodes[v].pos = pos;
            pos += (i64)layout->vnodes[v].extent;
        }
    }

    for(u32 it = 0; it < GRAPHITI_POSITIONING_ITERATIONS; it++)
    {
        for(u32 l = 1; l < layout->num_layers; l++)
            graphiti_layout_place_layer(layout, l, GRAPHITI_REF_UP, spacing, &scratch);

        for(u32 l = layout->num_layers - 1; l > 0; l--)
            graphiti_layout_place_layer(layout, l - 1, GRAPHITI_REF_DOWN, spacing, &scratch);
    }

    for(u32 l = 0; l < layout->num_layers; l++)
        graphiti_layout_place_layer(layout, l, GRAPHITI_REF_UP | GRAPHITI_REF_DOWN, spacing, &scratch);

    for(u32 l = 1; l < layout->num_layers; l++)
        graphiti_layout_place_layer(layout, l, GRAPHITI_REF_UP, spacing, &scratch);

    i64 min_pos = GRAPHITI_I64_MAX;

    for(u32 v = 0; v < layout->num_vnodes; v++)
        min_pos = GRAPHITI_MIN(min_pos, layout->vnodes[v].pos);

    for(u32 v = 0; v < layout->num_vnodes; v++)
        layout->vnodes[v].pos -= min_pos;

    GRAPHITI_FREE(data);
    GRAPHITI_FREE(block_count);

    return true;
}

/* Edge routing */

typedef struct {
    i64 lo;
    i64 hi;
    i64 key;
    u32 group;
    u32 track;
    u32* out_track;
} GraphitiInterval;

/* Output side turns go above everything they overlap with, input side turns below */
#define GRAPHITI_GROUP_OUTPUT_TURN 0
#define GRAPHITI_GROUP_RIGHT 1
#define GRAPHITI_GROUP_LEFT 2
#define GRAPHITI_GROUP_INPUT_TURN 3

int graphiti_interval_cmp(const void* lhs, const void* rhs)
{
    const GraphitiInterval* a = (const GraphitiInterval*)lhs;
    const GraphitiInterval* b = (const GraphitiInterval*)rhs;

    if(a->group != b->group)
        return a->group < b->group ? -1 : 1;

    if(a->key != b->key)
        return a->key < b->key ? -1 : 1;

    return a->lo < b->lo ? -1 : (a->lo > b->lo ? 1 : 0);
}

i64 graphiti_vedge_src_coord(GraphitiLayout* layout, GraphitiVEdge* vedge)
{
    return layout->vnodes[vedge->src].pos + (i64)vedge->src_off;
}

i64 graphiti_vedge_dst_coord(GraphitiLayout* layout, GraphitiVEdge* vedge)
{
    return layout->vnodes[vedge->dst].pos + (i64)vedge->dst_off;
}

i64 graphiti_turn_node_coord(GraphitiLayout* layout, GraphitiTurn* turn)
{
    return layout->vnodes[turn->node].pos + (i64)turn->node_off;
}

u32 graphiti_layout_turn_intervals(GraphitiLayout* layout,
                                   u32 layer,
                                   u32 side,
                                   GraphitiInterval* intervals)
{
    u32 count = 0;

    for(u32 i = layout->layer_turn_offsets[2 * layer + side]; i < layout->layer_turn_offsets[2 * layer + side + 1]; i++)
    {
        GraphitiTurn* turn = &layout->turns[layout->layer_turn_items[i]];
        i64 a = graphiti_turn_node_coord(layout, turn);
        i64 b = layout->vnodes[turn->lane].pos;
        i64 length = a < b ? b - a : a - b;

        intervals[count].lo = GRAPHITI_MIN(a, b);
        intervals[count].hi = GRAPHITI_MAX(a, b);
        intervals[count].group = side == GRAPHITI_SIDE_OUTPUT ? GRAPHITI_GROUP_OUTPUT_TURN : GRAPHITI_GROUP_INPUT_TURN;
        intervals[count].key = side == GRAPHITI_SIDE_OUTPUT ? length : -length;
        intervals[count].out_track = &turn->track;
        count++;
    }

    return count;
}

u32 graphiti_assign_tracks(GraphitiInterval* intervals, u32 count)
{
    qsort(intervals, count, sizeof(GraphitiInterval), graphiti_interval_cmp);

    u32 num_tracks = 0;

    for(u32 i = 0; i < count; i++)
    {
        GraphitiInterval* current = &intervals[i];
        u32 track = 0;

        for(u32 k = 0; k < i; k++)
        {
            GraphitiInterval* other = &intervals[k];

            if((other->group == GRAPHITI_GROUP_OUTPUT_TURN || current->group == GRAPHITI_GROUP_INPUT_TURN) &&
               current->hi + 1 >= other->lo && other->hi + 1 >= current->lo)
                track = GRAPHITI_MAX(track, other->track + 1);
        }

        for(;;)
        {
            bool free_track = true;

            for(u32 k = 0; k < i && free_track; k++)
            {
                if(intervals[k].track != track)
                    continue;

                free_track = current->hi + 1 < intervals[k].lo ||
                             intervals[k].hi + 1 < current->lo;
            }

            if(free_track)
                break;

            track++;
        }

        current->track = track;
        *current->out_track = track;
        num_tracks = GRAPHITI_MAX(num_tracks, track + 1);
    }

    return num_tracks;
}

bool graphiti_layout_route(GraphitiLayout* layout, u32 layer_spacing)
{
    u64 max_intervals = (u64)layout->num_vedges + layout->num_turns;
    GraphitiInterval* intervals = (GraphitiInterval*)graphiti_alloc_zero(max_intervals * sizeof(GraphitiInterval));

    if(intervals == NULL)
        return false;

    for(u32 c = 0; c <= layout->num_layers; c++)
    {
        u32 count = 0;

        if(c < layout->num_layers)
            count += graphiti_layout_turn_intervals(layout, c, GRAPHITI_SIDE_INPUT, intervals);

        if(c > 0)
        {
            u32 l = c - 1;

            count += graphiti_layout_turn_intervals(layout, l, GRAPHITI_SIDE_OUTPUT, intervals + count);

            for(u32 i = layout->layer_offsets[l]; i < layout->layer_offsets[l + 1]; i++)
            {
                u32 v = layout->layer_items[i];

                layout->layer_size[l] = GRAPHITI_MAX(layout->layer_size[l], layout->vnodes[v].layer_extent);

                for(u32 j = layout->down_offsets[v]; j < layout->down_offsets[v + 1]; j++)
                {
                    GraphitiVEdge* vedge = &layout->vedges[layout->down_items[j]];
                    i64 a = graphiti_vedge_src_coord(layout, vedge);
                    i64 b = graphiti_vedge_dst_coord(layout, vedge);

                    vedge->track = GRAPHITI_NO_TRACK;

                    if(a == b)
                        continue;

                    intervals[count].lo = GRAPHITI_MIN(a, b);
                    intervals[count].hi = GRAPHITI_MAX(a, b);
                    intervals[count].group = b > a ? GRAPHITI_GROUP_RIGHT : GRAPHITI_GROUP_LEFT;
                    intervals[count].key = b > a ? -a : a;
                    intervals[count].out_track = &vedge->track;
                    count++;
                }
            }

            layout->layer_size[l] = GRAPHITI_MAX(layout->layer_size[l], 1);
        }

        u32 num_tracks = graphiti_assign_tracks(intervals, count);
        bool outer = c == 0 || c == layout->num_layers;

        layout->channel_tracks[c] = num_tracks;

        if(outer)
            layout->channel_size[c] = num_tracks > 0 ? num_tracks + 1 : 0;
        else
            layout->channel_size[c] = GRAPHITI_MAX(layer_spacing, num_tracks > 0 ? num_tracks + 2 : 1);
    }

    GRAPHITI_FREE(intervals);

    u32 start = layout->channel_size[0];

    for(u32 l = 0; l < layout->num_layers; l++)
    {
        layout->layer_start[l] = start;
        start += layout->layer_size[l] + layout->channel_size[l + 1];
    }

    return true;
}

/* Rendering */

void graphiti_layout_to_canvas(GraphitiLayout* layout,
                               i64 in_layer,
                               i64 layer_axis,
                               u32* x,
                               u32* y)
{
    if(layout->direction == GraphitiDirection_TopDown)
    {
        *x = layout->x_padding + (u32)in_layer;
        *y = layout->y_padding + (u32)layer_axis;
    }
    else
    {
        *x = layout->x_padding + (u32)layer_axis;
        *y = layout->y_padding + (u32)in_layer;
    }
}

void graphiti_bits_polyline(GraphitiLayout* layout,
                            u8* bits,
                            const u32* xs,
                            const u32* ys,
                            u32 num_points,
                            u8 entry,
                            u8 exit)
{
    u32 width = layout->canvas_width;

    bits[(u64)ys[0] * width + xs[0]] |= entry;
    bits[(u64)ys[num_points - 1] * width + xs[num_points - 1]] |= exit;

    for(u32 p = 0; p + 1 < num_points; p++)
    {
        u32 x = xs[p];
        u32 y = ys[p];
        u32 tx = xs[p + 1];
        u32 ty = ys[p + 1];

        if(x == tx && y == ty)
            continue;

        u8 out_bit = tx > x ? GRAPHITI_BIT_RIGHT : tx < x ? GRAPHITI_BIT_LEFT :
                     ty > y ? GRAPHITI_BIT_DOWN : GRAPHITI_BIT_UP;
        u8 in_bit = out_bit == GRAPHITI_BIT_RIGHT ? GRAPHITI_BIT_LEFT :
                    out_bit == GRAPHITI_BIT_LEFT ? GRAPHITI_BIT_RIGHT :
                    out_bit == GRAPHITI_BIT_DOWN ? GRAPHITI_BIT_UP : GRAPHITI_BIT_DOWN;

        while(x != tx || y != ty)
        {
            bits[(u64)y * width + x] |= out_bit;

            x = tx > x ? x + 1 : (tx < x ? x - 1 : x);
            y = ty > y ? y + 1 : (ty < y ? y - 1 : y);

            bits[(u64)y * width + x] |= in_bit;
        }
    }
}

i64 graphiti_layout_track_row(GraphitiLayout* layout, u32 channel, u32 track)
{
    if(channel == 0)
        return (i64)track;

    u32 start = layout->layer_start[channel - 1] + layout->layer_size[channel - 1];
    u32 margin = channel == layout->num_layers ? 1 :
                                                 (layout->channel_size[channel] - layout->channel_tracks[channel]) / 2;

    return (i64)start + (i64)margin + (i64)track;
}

char graphiti_bits_to_char(u8 bits)
{
    u32 count = (u32)((bits & GRAPHITI_BIT_UP) != 0) + (u32)((bits & GRAPHITI_BIT_DOWN) != 0) +
                (u32)((bits & GRAPHITI_BIT_LEFT) != 0) + (u32)((bits & GRAPHITI_BIT_RIGHT) != 0);

    if(count >= 3)
        return GRAPHITI_CONN_CROSS_CHAR;

    if((bits & (GRAPHITI_BIT_UP | GRAPHITI_BIT_DOWN)) == (GRAPHITI_BIT_UP | GRAPHITI_BIT_DOWN))
        return GRAPHITI_CONN_VERTICAL_CHAR;

    if((bits & (GRAPHITI_BIT_LEFT | GRAPHITI_BIT_RIGHT)) == (GRAPHITI_BIT_LEFT | GRAPHITI_BIT_RIGHT))
        return GRAPHITI_CONN_HORIZONTAL_CHAR;

    if(count == 2)
        return (bits & GRAPHITI_BIT_DOWN) ? GRAPHITI_CONN_HTOV_CHAR : GRAPHITI_CONN_VTOH_CHAR;

    return (bits & (GRAPHITI_BIT_UP | GRAPHITI_BIT_DOWN)) ? GRAPHITI_CONN_VERTICAL_CHAR :
                                                            GRAPHITI_CONN_HORIZONTAL_CHAR;
}

void graphiti_draw_node(GraphitiLayout* layout, GraphitiNode* node, GraphitiAlign alignment, u32 wrap)
{
    char* canvas = layout->canvas;
    u32 width = layout->canvas_width;
    u32 x = node->x;
    u32 y = node->y;
    u32 w = node->width;
    u32 h = node->height;

#define DRAW_AT(dx, dy, c) canvas[(u64)(y + (dy)) * width + x + (dx)] = (c)

    for(u32 i = 1; i + 1 < w; i++)
    {
        DRAW_AT(i, 0, GRAPHITI_NODE_HORIZONTAL_CHAR);
        DRAW_AT(i, h - 1, GRAPHITI_NODE_HORIZONTAL_CHAR);
    }

    for(u32 j = 1; j + 1 < h; j++)
    {
        DRAW_AT(0, j, GRAPHITI_NODE_VERTICAL_CHAR);
        DRAW_AT(w - 1, j, GRAPHITI_NODE_VERTICAL_CHAR);

        for(u32 i = 1; i + 1 < w; i++)
            DRAW_AT(i, j, ' ');
    }

    DRAW_AT(0, 0, GRAPHITI_NODE_CORNER_CHAR);
    DRAW_AT(w - 1, 0, GRAPHITI_NODE_CORNER_CHAR);
    DRAW_AT(0, h - 1, GRAPHITI_NODE_CORNER_CHAR);
    DRAW_AT(w - 1, h - 1, GRAPHITI_NODE_CORNER_CHAR);

    u32 inner_w = w - 2;
    u32 line_y = 1 + (h - 2 - node->content_height) / 2;
    u32 cursor = 0;
    u32 start;
    u32 sz;

    while(graphiti_content_next_line(node->content, node->content_sz, wrap, &cursor, &start, &sz))
    {
        u32 line_x = alignment == GraphitiAlign_Left ? 0 :
                     alignment == GraphitiAlign_Right ? inner_w - sz :
                                                        (inner_w - sz) / 2;

        for(u32 i = 0; i < sz; i++)
        {
            char c = node->content[start + i];
            DRAW_AT(1 + line_x + i, line_y, (c >= 32 && c < 127) ? c : ' ');
        }

        line_y++;
    }

#undef DRAW_AT
}

void graphiti_draw_port(GraphitiLayout* layout, GraphitiNode* node, u32 side, u32 offset)
{
    bool top_down = layout->direction == GraphitiDirection_TopDown;
    bool output = side == GRAPHITI_SIDE_OUTPUT;
    u32 x = node->x + (top_down ? offset : (output ? node->width - 1 : 0));
    u32 y = node->y + (top_down ? (output ? node->height - 1 : 0) : offset);

    layout->canvas[(u64)y * layout->canvas_width + x] = output ? GRAPHITI_PORT_TAIL_CHAR : (top_down ? 'v' : '>');
}

bool graphiti_layout_render(GraphitiGraph* graph, GraphitiOptions* options)
{
    GraphitiLayout* layout = &graph->layout;
    bool top_down = layout->direction == GraphitiDirection_TopDown;
    u32 wrap = options->max_width == 0 ? GRAPHITI_NO_WRAP : options->max_width;

    i64 in_layer_total = 0;

    for(u32 v = 0; v < layout->num_vnodes; v++)
        in_layer_total = GRAPHITI_MAX(in_layer_total, layout->vnodes[v].pos + (i64)layout->vnodes[v].extent);

    u32 last = layout->num_layers - 1;
    u32 layer_total = layout->layer_start[last] + layout->layer_size[last] + layout->channel_size[last + 1];

    layout->canvas_width = 2 * layout->x_padding + (top_down ? (u32)in_layer_total : layer_total);
    layout->canvas_height = 2 * layout->y_padding + (top_down ? layer_total : (u32)in_layer_total);

    u64 canvas_sz = (u64)layout->canvas_width * layout->canvas_height;

    layout->canvas = (char*)GRAPHITI_MALLOC(canvas_sz == 0 ? 1 : canvas_sz);
    u8* bits = (u8*)graphiti_alloc_zero(canvas_sz);

    if(layout->canvas == NULL || bits == NULL)
    {
        GRAPHITI_FREE(bits);
        return false;
    }

    for(u32 v = 0; v < layout->num_nodes; v++)
    {
        GraphitiNode* node = &graph->nodes[v];
        GraphitiVNode* vnode = &layout->vnodes[v];

        graphiti_layout_to_canvas(layout, vnode->pos, layout->layer_start[vnode->layer], &node->x, &node->y);
    }

    u8 entry = top_down ? GRAPHITI_BIT_UP : GRAPHITI_BIT_LEFT;
    u8 exit = top_down ? GRAPHITI_BIT_DOWN : GRAPHITI_BIT_RIGHT;
    u32 xs[4];
    u32 ys[4];

    for(u32 e = 0; e < layout->num_vedges; e++)
    {
        GraphitiVEdge* vedge = &layout->vedges[e];
        u32 l = layout->vnodes[vedge->src].layer;
        u32 channel_start = layout->layer_start[l] + layout->layer_size[l];

        i64 a = graphiti_vedge_src_coord(layout, vedge);
        i64 b = graphiti_vedge_dst_coord(layout, vedge);

        i64 start = vedge->src < layout->num_nodes ? (i64)layout->layer_start[l] + (i64)layout->vnodes[vedge->src].layer_extent :
                                                     (i64)channel_start;
        i64 end = vedge->dst < layout->num_nodes ? (i64)layout->layer_start[l + 1] - 1 :
                                                   (i64)layout->layer_start[l + 1] + (i64)layout->layer_size[l + 1] - 1;

        if(vedge->track == GRAPHITI_NO_TRACK)
        {
            graphiti_layout_to_canvas(layout, a, start, &xs[0], &ys[0]);
            graphiti_layout_to_canvas(layout, a, end, &xs[1], &ys[1]);
            graphiti_bits_polyline(layout, bits, xs, ys, 2, entry, exit);
        }
        else
        {
            i64 row = graphiti_layout_track_row(layout, l + 1, vedge->track);

            graphiti_layout_to_canvas(layout, a, start, &xs[0], &ys[0]);
            graphiti_layout_to_canvas(layout, a, row, &xs[1], &ys[1]);
            graphiti_layout_to_canvas(layout, b, row, &xs[2], &ys[2]);
            graphiti_layout_to_canvas(layout, b, end, &xs[3], &ys[3]);
            graphiti_bits_polyline(layout, bits, xs, ys, 4, entry, exit);
        }
    }

    for(u32 t = 0; t < layout->num_turns; t++)
    {
        GraphitiTurn* turn = &layout->turns[t];
        bool output = (t & 1) == GRAPHITI_SIDE_OUTPUT;
        u32 l = layout->vnodes[turn->node].layer;

        i64 a = graphiti_turn_node_coord(layout, turn);
        i64 b = layout->vnodes[turn->lane].pos;
        i64 row = graphiti_layout_track_row(layout, output ? l + 1 : l, turn->track);
        i64 layer_end = (i64)layout->layer_start[l] + (i64)layout->layer_size[l];
        i64 start = output ? (i64)layout->layer_start[l] + (i64)layout->vnodes[turn->node].layer_extent :
                             (i64)layout->layer_start[l] - 1;
        i64 end = output ? layer_end : layer_end - 1;
        u8 side = output ? entry : exit;

        graphiti_layout_to_canvas(layout, a, start, &xs[0], &ys[0]);
        graphiti_layout_to_canvas(layout, a, row, &xs[1], &ys[1]);
        graphiti_layout_to_canvas(layout, b, row, &xs[2], &ys[2]);
        graphiti_layout_to_canvas(layout, b, end, &xs[3], &ys[3]);
        graphiti_bits_polyline(layout, bits, xs, ys, 4, side, side);
    }

    for(u64 i = 0; i < canvas_sz; i++)
        layout->canvas[i] = bits[i] != 0 ? graphiti_bits_to_char(bits[i]) : ' ';

    GRAPHITI_FREE(bits);

    for(u32 v = 0; v < layout->num_nodes; v++)
        graphiti_draw_node(layout, &graph->nodes[v], options->alignment, wrap);

    for(u32 e = 0; e < layout->num_vedges; e++)
    {
        GraphitiVEdge* vedge = &layout->vedges[e];

        if(vedge->src < layout->num_nodes)
            graphiti_draw_port(layout, &graph->nodes[vedge->src], GRAPHITI_SIDE_OUTPUT, vedge->src_off);

        if(vedge->dst < layout->num_nodes)
            graphiti_draw_port(layout, &graph->nodes[vedge->dst], GRAPHITI_SIDE_INPUT, vedge->dst_off);
    }

    for(u32 t = 0; t < layout->num_turns; t++)
        graphiti_draw_port(layout, &graph->nodes[layout->turns[t].node], t & 1, layout->turns[t].node_off);

    return true;
}

bool graphiti_layout_graph(GraphitiGraph* graph, GraphitiOptions* options)
{
    GRAPHITI_ASSERT(graph != NULL, "graph is NULL");
    GRAPHITI_ASSERT(options != NULL, "options is NULL");

    graphiti_dbg("Starting graph layout\n");

    GraphitiLayout* layout = &graph->layout;
    graphiti_layout_free(layout);

    layout->direction = options->direction;
    layout->x_padding = options->x_padding;
    layout->y_padding = options->y_padding;
    layout->num_nodes = graph->num_nodes;

    if(graph->num_nodes == 0)
        return true;

    u32 wrap = options->max_width == 0 ? GRAPHITI_NO_WRAP : options->max_width;

    for(u32 v = 0; v < graph->num_nodes; v++)
        graphiti_node_measure(&graph->nodes[v], wrap);

    bool top_down = options->direction == GraphitiDirection_TopDown;
    u32 in_layer_spacing = top_down ? options->x_spacing : options->y_spacing;
    u32 layer_spacing = top_down ? options->y_spacing : options->x_spacing;

    u32* layers = (u32*)graphiti_alloc_zero((u64)graph->num_nodes * sizeof(u32));
    layout->back = (bool*)graphiti_alloc_zero((u64)graph->num_edges * sizeof(bool));
    u32 num_layers = 0;

    bool success = layers != NULL && layout->back != NULL &&
                   graphiti_layout_remove_cycles(graph, layout->back) &&
                   graphiti_layout_assign_layers(graph, layout->back, layers, &num_layers) &&
                   graphiti_layout_build(graph, layers, num_layers) &&
                   graphiti_layout_order(layout);

    GRAPHITI_FREE(layers);

    if(success)
    {
        graphiti_layout_sizes(graph);

        success = graphiti_layout_position(layout, GRAPHITI_MAX(in_layer_spacing, 1)) &&
                  graphiti_layout_route(layout, layer_spacing) &&
                  graphiti_layout_render(graph, options);
    }

    if(!success)
    {
        graphiti_err("Error during graph layout\n");
        graphiti_layout_free(layout);
        return false;
    }

    graphiti_dbg("Finished graph layout (layers: %u, vnodes: %u, width: %u, height: %u)\n",
                 layout->num_layers,
                 layout->num_vnodes,
                 layout->canvas_width,
                 layout->canvas_height);

    return true;
}

/*******/
/* TUI */

#if !defined(GRAPHITI_NO_TUI)

typedef struct {
#if defined(_WIN32)
    HANDLE in;
    HANDLE out;
    DWORD in_mode;
    DWORD out_mode;
#else
    struct termios original;
#endif /* defined(_WIN32) */
} GraphitiTerm;

bool graphiti_term_is_tty(void)
{
#if defined(_WIN32)
    return _isatty(_fileno(stdin)) && _isatty(_fileno(stdout));
#else
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif /* defined(_WIN32) */
}

void graphiti_term_write(const char* data, u64 sz)
{
    fwrite(data, 1, (size_t)sz, stdout);
    fflush(stdout);
}

bool graphiti_term_begin(GraphitiTerm* term)
{
#if defined(_WIN32)
#if !defined(ENABLE_VIRTUAL_TERMINAL_PROCESSING)
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif /* !defined(ENABLE_VIRTUAL_TERMINAL_PROCESSING) */
    term->in = GetStdHandle(STD_INPUT_HANDLE);
    term->out = GetStdHandle(STD_OUTPUT_HANDLE);

    if(!GetConsoleMode(term->in, &term->in_mode) || !GetConsoleMode(term->out, &term->out_mode))
        return false;

    if(!SetConsoleMode(term->out, term->out_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
        return false;
#else
    if(tcgetattr(STDIN_FILENO, &term->original) != 0)
        return false;

    struct termios raw = term->original;
    raw.c_lflag &= ~(tcflag_t)(ICANON | ECHO | ISIG | IEXTEN);
    raw.c_iflag &= ~(tcflag_t)(IXON | ICRNL);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if(tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0)
        return false;
#endif /* defined(_WIN32) */

    const char* enter = "\x1b[?1049h\x1b[?25l\x1b[2J";
    graphiti_term_write(enter, strlen(enter));

    return true;
}

void graphiti_term_end(GraphitiTerm* term)
{
    const char* leave = "\x1b[0m\x1b[?25h\x1b[?1049l";
    graphiti_term_write(leave, strlen(leave));

#if defined(_WIN32)
    SetConsoleMode(term->in, term->in_mode);
    SetConsoleMode(term->out, term->out_mode);
#else
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &term->original);
#endif /* defined(_WIN32) */
}

void graphiti_term_size(u32* cols, u32* rows)
{
    *cols = 80;
    *rows = 24;

#if defined(_WIN32)
    CONSOLE_SCREEN_BUFFER_INFO info;

    if(GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
    {
        *cols = (u32)(info.srWindow.Right - info.srWindow.Left + 1);
        *rows = (u32)(info.srWindow.Bottom - info.srWindow.Top + 1);
    }
#else
    struct winsize ws;

    if(ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0)
    {
        *cols = ws.ws_col;
        *rows = ws.ws_row;
    }
#endif /* defined(_WIN32) */
}

int graphiti_term_read_key(void)
{
#if defined(_WIN32)
    int c = _getch();

    if(c == 0 || c == 0xE0)
    {
        _getch();
        return 0;
    }

    return c;
#else
    unsigned char c;

    return read(STDIN_FILENO, &c, 1) == 1 ? (int)c : -1;
#endif /* defined(_WIN32) */
}

typedef struct {
    char* data;
    u64 size;
    u64 capacity;
} GraphitiBuffer;

bool graphiti_buffer_append(GraphitiBuffer* buffer, const char* data, u64 sz)
{
    if(buffer->size + sz > buffer->capacity)
    {
        u64 new_capacity = GRAPHITI_MAX(buffer->capacity * 2, buffer->size + sz + 4096);
        char* new_data = (char*)GRAPHITI_REALLOC(buffer->data, new_capacity);

        if(new_data == NULL)
            return false;

        buffer->data = new_data;
        buffer->capacity = new_capacity;
    }

    memcpy(buffer->data + buffer->size, data, sz);
    buffer->size += sz;

    return true;
}

bool graphiti_buffer_append_str(GraphitiBuffer* buffer, const char* str)
{
    return graphiti_buffer_append(buffer, str, strlen(str));
}

i64 graphiti_show_in_layer_center(GraphitiGraph* graph, u32 node)
{
    GraphitiNode* n = &graph->nodes[node];

    return graph->layout.direction == GraphitiDirection_TopDown ? (i64)n->x + (i64)n->width / 2 :
                                                                  (i64)n->y + (i64)n->height / 2;
}

u32 graphiti_show_step_in_layer(GraphitiGraph* graph, u32 node, i32 step)
{
    GraphitiLayout* layout = &graph->layout;
    u32 layer = layout->vnodes[node].layer;
    u32 begin = layout->layer_offsets[layer];
    u32 count = layout->layer_offsets[layer + 1] - begin;

    for(i64 i = (i64)layout->vnodes[node].order + step; i >= 0 && i < (i64)count; i += step)
    {
        u32 v = layout->layer_items[begin + (u32)i];

        if(v < layout->num_nodes)
            return v;
    }

    return node;
}

u32 graphiti_show_step_layer(GraphitiGraph* graph, u32 node, i32 step)
{
    GraphitiLayout* layout = &graph->layout;
    i64 layer = (i64)layout->vnodes[node].layer + step;

    if(layer < 0 || layer >= (i64)layout->num_layers)
        return node;

    i64 center = graphiti_show_in_layer_center(graph, node);
    i64 best_dist = GRAPHITI_I64_MAX;
    u32 best = node;

    for(u32 i = layout->layer_offsets[layer]; i < layout->layer_offsets[layer + 1]; i++)
    {
        u32 v = layout->layer_items[i];

        if(v >= layout->num_nodes)
            continue;

        i64 dist = graphiti_show_in_layer_center(graph, v) - center;
        dist = dist < 0 ? -dist : dist;

        if(dist < best_dist)
        {
            best_dist = dist;
            best = v;
        }
    }

    return best;
}

u32 graphiti_show_follow(GraphitiGraph* graph, u32 node, bool forward)
{
    for(u32 e = 0; e < graph->num_edges; e++)
    {
        GraphitiEdge* edge = &graph->edges[e];

        if(edge->src == edge->dst)
            continue;

        if(forward && edge->src == node)
            return edge->dst;

        if(!forward && edge->dst == node)
            return edge->src;
    }

    return node;
}

u32 graphiti_show_edge_node(GraphitiGraph* graph, bool last)
{
    GraphitiLayout* layout = &graph->layout;
    u32 layer = last ? layout->num_layers - 1 : 0;
    u32 begin = layout->layer_offsets[layer];
    u32 end = layout->layer_offsets[layer + 1];

    for(u32 i = 0; i < end - begin; i++)
    {
        u32 v = layout->layer_items[last ? end - 1 - i : begin + i];

        if(v < layout->num_nodes)
            return v;
    }

    return 0;
}

i64 graphiti_show_scroll(i64 view, i64 lo, i64 hi, i64 view_sz, i64 canvas_sz)
{
    if(lo < view || hi > view + view_sz)
        view = (lo + hi) / 2 - view_sz / 2;

    view = GRAPHITI_MIN(view, canvas_sz - view_sz);

    return GRAPHITI_MAX(view, 0);
}

bool graphiti_show_render(GraphitiGraph* graph,
                          GraphitiBuffer* buffer,
                          u32 current,
                          i64 view_x,
                          i64 view_y,
                          u32 cols,
                          u32 rows)
{
    GraphitiLayout* layout = &graph->layout;
    GraphitiNode* node = &graph->nodes[current];
    char tmp[64];
    bool ok = true;

    buffer->size = 0;

    for(u32 r = 0; r + 1 < rows; r++)
    {
        i64 cy = view_y + r;

        snprintf(tmp, sizeof(tmp), "\x1b[%u;1H", r + 1);
        ok &= graphiti_buffer_append_str(buffer, tmp);

        if(cy < (i64)layout->canvas_height)
        {
            bool in_box_row = cy >= (i64)node->y && cy < (i64)(node->y + node->height);
            i64 end = GRAPHITI_MIN(view_x + (i64)cols, (i64)layout->canvas_width);
            i64 hl_start = GRAPHITI_MAX((i64)node->x, view_x);
            i64 hl_end = GRAPHITI_MIN((i64)(node->x + node->width), end);

            for(i64 cx = view_x; cx < end; cx++)
            {
                if(in_box_row && cx == hl_start)
                    ok &= graphiti_buffer_append_str(buffer, "\x1b[7m");

                ok &= graphiti_buffer_append(buffer, layout->canvas + (u64)cy * layout->canvas_width + (u64)cx, 1);

                if(in_box_row && cx + 1 == hl_end)
                    ok &= graphiti_buffer_append_str(buffer, "\x1b[0m");
            }
        }

        ok &= graphiti_buffer_append_str(buffer, "\x1b[K");
    }

    snprintf(tmp, sizeof(tmp), "\x1b[%u;1H\x1b[7m", rows);
    ok &= graphiti_buffer_append_str(buffer, tmp);

    u32 cursor = 0;
    u32 start = 0;
    u32 sz = 0;
    graphiti_content_next_line(node->content, node->content_sz, GRAPHITI_NO_WRAP, &cursor, &start, &sz);

    char status[256];
    int status_sz = snprintf(status,
                             sizeof(status),
                             " [%u] %.*s | hjkl: move  n/p: next/prev  g/G: first/last  q: quit",
                             current,
                             (int)GRAPHITI_MIN(sz, 64u),
                             node->content + start);

    u32 status_len = (u32)GRAPHITI_MIN((u32)GRAPHITI_MAX(status_sz, 0), (u32)sizeof(status) - 1);

    for(u32 i = 0; i < status_len; i++)
        if((unsigned char)status[i] < 32 || (unsigned char)status[i] >= 127)
            status[i] = ' ';

    ok &= graphiti_buffer_append(buffer, status, GRAPHITI_MIN(status_len, cols));

    for(u32 i = status_len; i < cols; i++)
        ok &= graphiti_buffer_append(buffer, " ", 1);

    ok &= graphiti_buffer_append_str(buffer, "\x1b[0m");

    return ok;
}

void graphiti_graph_show(GraphitiGraph* graph, GraphitiOptions* options)
{
    GRAPHITI_ASSERT(graph != NULL, "graph is NULL");

    if(!graphiti_term_is_tty())
    {
        graphiti_print_graph(graph, options);
        return;
    }

    if(!graphiti_layout_graph(graph, options) || graph->num_nodes == 0)
        return;

    GraphitiTerm term;

    if(!graphiti_term_begin(&term))
    {
        graphiti_err("Cannot initialize the terminal\n");
        return;
    }

    GraphitiLayout* layout = &graph->layout;
    bool top_down = layout->direction == GraphitiDirection_TopDown;
    GraphitiBuffer buffer = { NULL, 0, 0 };
    u32 current = graphiti_show_edge_node(graph, false);
    i64 view_x = 0;
    i64 view_y = 0;
    bool running = true;

    while(running)
    {
        u32 cols;
        u32 rows;
        graphiti_term_size(&cols, &rows);
        rows = GRAPHITI_MAX(rows, 2u);

        GraphitiNode* node = &graph->nodes[current];

        view_x = graphiti_show_scroll(view_x,
                                      (i64)node->x,
                                      (i64)(node->x + node->width),
                                      (i64)cols,
                                      (i64)layout->canvas_width);
        view_y = graphiti_show_scroll(view_y,
                                      (i64)node->y,
                                      (i64)(node->y + node->height),
                                      (i64)rows - 1,
                                      (i64)layout->canvas_height);

        if(!graphiti_show_render(graph, &buffer, current, view_x, view_y, cols, rows))
            break;

        graphiti_term_write(buffer.data, buffer.size);

        switch(graphiti_term_read_key())
        {
            case 'h':
                current = top_down ? graphiti_show_step_in_layer(graph, current, -1) :
                                     graphiti_show_step_layer(graph, current, -1);
                break;
            case 'l':
                current = top_down ? graphiti_show_step_in_layer(graph, current, 1) :
                                     graphiti_show_step_layer(graph, current, 1);
                break;
            case 'j':
                current = top_down ? graphiti_show_step_layer(graph, current, 1) :
                                     graphiti_show_step_in_layer(graph, current, 1);
                break;
            case 'k':
                current = top_down ? graphiti_show_step_layer(graph, current, -1) :
                                     graphiti_show_step_in_layer(graph, current, -1);
                break;
            case 'n':
                current = graphiti_show_follow(graph, current, true);
                break;
            case 'p':
                current = graphiti_show_follow(graph, current, false);
                break;
            case 'g':
                current = graphiti_show_edge_node(graph, false);
                break;
            case 'G':
                current = graphiti_show_edge_node(graph, true);
                break;
            case 'q':
            case 3:
            case -1:
                running = false;
                break;
            default:
                break;
        }
    }

    GRAPHITI_FREE(buffer.data);

    graphiti_term_end(&term);
}

#else

void graphiti_graph_show(GraphitiGraph* graph, GraphitiOptions* options)
{
    graphiti_print_graph(graph, options);
}

#endif /* !defined(GRAPHITI_NO_TUI) */

#endif /* defined(GRAPHITI_IMPLEMENTATION) */

#endif /* !defined(__GRAPHITI_HEADER) */
