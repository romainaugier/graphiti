/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025 - Present Romain Augier */
/* All rights reserved. */

#if !defined(__GRAPHITI_HEADER)
#define __GRAPHITI_HEADER

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/*
 * For now, no official techniques has been implemented,
 * only a simple idea I had while having insomnia
 *
 * For the future:
 *     - https://www.graphviz.org/documentation/TSE93.pdf
 */

/**************/
/* Public API */
/**************/

typedef struct GraphitiGraph GraphitiGraph;
typedef struct GraphitiNode GraphitiNode;
typedef unsigned long long GraphitiNodeID;

typedef enum {
    GraphitiAlign_Center,
    GraphitiAlign_Right,
    GraphitiAlign_Left,
} GraphitiAlign;

typedef enum {
    GraphitiPack_Tight,
    GraphitiPack_Expand,
} GraphitiPack;

typedef struct {
    unsigned int max_width;
    unsigned int x_padding;
    unsigned int y_padding;
    unsigned int x_spacing;
    unsigned int y_spacing;
    GraphitiAlign alignment;
    GraphitiPack pack;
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
 * If copy_content is set to true, the node will allocate memory to copy the content.
 * If the passed content oulives the graph, it's better to avoid copying it so
 * you can set it to false.
 */
GraphitiNodeID graphiti_add_node(GraphitiGraph* graph,
                                 const char* content,
                                 size_t content_sz,
                                 bool copy_content);

/*
 *
 */
bool graphiti_connect_nodes(GraphitiGraph* graph,
                            GraphitiNodeID out,
                            GraphitiNodeID in);

/*
 *
 */
void graphiti_print_graph(GraphitiGraph* graph,
                          GraphitiOptions* options);

/**************************/
/* Private Implementation */
/**************************/

#if defined(GRAPHITI_IMPLEMENTATION)

#if !defined(GRAPHITI_MAX_INPUTS)
#define GRAPHITI_MAX_INPUTS 8
#endif /* !defined(GRAPHITI_MAX_INPUTS) */

#if !defined(GRAPHITI_MAX_OUTPUTS)
#define GRAPHITI_MAX_OUTPUTS 8
#endif /* !defined(GRAPHITI_MAX_OUTPUTS) */

#define GRAPHITI_GRAPH_INITIAL_CAPACITY 16

#define GRAPHITI_GOLDEN_RATIO ((double)1.6180339887498948482045868343656381177203091798057628)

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

#define GRAPHITI_U32_MAX 0xffffffff
#define GRAPHITI_U64_MAX 0xffffffffffffffff

/*****************/
/* Useful macros */

#define GRAPHITI_ERR(msg, ...) fprintf(stderr, msg, __VA_ARGS__)
#define GRAPHITI_ASSERT(expr, msg) \
    if(!(expr)) { fprintf(stderr, "Graphiti Assertion failed: %s (%s at line: %d)", msg, __FILE__, __LINE__); abort(); }

#if defined(GRAPHITI_DEBUG)
#define GRAPHITI_DBG(msg, ...) fprintf(stdout, msg, __VA_ARGS__)
#else
#define GRAPHITI_DBG(msg, ...)
#endif /* defined(GRAPHITI_DEBUG) */

#define GRAPHITI_MIN(lhs, rhs) ((lhs) < (rhs) ? (lhs) : (rhs))
#define GRAPHITI_MAX(lhs, rhs) ((lhs) > (rhs) ? (lhs) : (rhs))

#if defined(_MSC_VER)
#include <malloc.h>
#define GRAPHITI_ALLOCA(size) _malloca((size))
#elif defined(__GNUC__) || defined(__clang__)
#define GRAPHITI_ALLOCA(size) alloca((size))
#endif /* defined(_MSC_VER) */

#if defined(_MSC_VER)
#define GRAPHITI_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define GRAPHITI_INLINE __attribute__((always_inline))
#endif /* defined(_MSC_VER) */

/*
 * What could be the safest maximum size we can allocate using alloca ?
 */
#define GRAPHITI_ALLOCA_MAX_SZ (4096 * 4)

/********************/
/* Intrinsics utils */

#if defined(GRAPHITI_USE_SSE)
#include <immintrin.h>
#endif /* defined(GRAPHITI_USE_SSE) */

/***********************************************/
/* Small and simple local queue implementation */

#define GRAPHITI_SQ_NEW(type, name, cap)                       \
    type* name##_sq_ptr = GRAPHITI_ALLOCA(cap * sizeof(type)); \
    u64 name##_sq_cap = cap;                                   \
    u64 name##_sq_head = 0;                                    \
    u64 name##_sq_tail = 0;

#define GRAPHITI_SQ_IS_EMPTY(name) \
    (name##_sq_head == name##_sq_tail)

#define GRAPHITI_SQ_IS_FULL(name) \
    (((name##_sq_tail + 1) % name##_sq_cap) == name##_sq_head)

#define GRAPHITI_SQ_PUSH(name, e)                          \
    name##_sq_ptr[name##_sq_tail] = e;                     \
    name##_sq_tail = (name##_sq_tail + 1) % name##_sq_cap;

#define GRAPHITI_SQ_POPLEFT(name)                          \
    name##_sq_ptr[name##_sq_head];                         \
    name##_sq_head = (name##_sq_head + 1) % name##_sq_cap;

/******************************************/
/*
 * |  | -> minimum width of a node, without any content
 *
 * -
 *    -> minimum height of a node, without any content
 * -
 *
 * +-+
 * | |
 * +-+
 *
 */
#define GRAPHITI_NODE_WIDTH 2
#define GRAPHITI_NODE_HEIGHT 2

#define GRAPHITI_INVALID_NODE_ID GRAPHITI_U64_MAX

#define GRAPHITI_CONTENT_NO_WRAP GRAPHITI_U32_MAX

/*************/
/* Internals */

/* Utilities for 2D */

typedef struct {
    u32 x;
    u32 y;
} GraphitiPoint2D;

typedef struct {
    GraphitiPoint2D min;
    GraphitiPoint2D max;
} GraphitiBounds2D;

GRAPHITI_INLINE void graphiti_bounds_2d_zero_init(GraphitiBounds2D* bounds)
{
    memset(bounds, 0, sizeof(GraphitiBounds2D));
}

GRAPHITI_INLINE bool graphiti_bounds_2d_intersect(GraphitiBounds2D* bounds,
                                                  GraphitiPoint2D pt)
{
    return pt.x >= bounds->min.x &&
           (pt.x - bounds->max.x) >= 0 &&
           pt.y >= bounds->min.y &&
           (pt.y - bounds->max.y) >= 0;
}

GRAPHITI_INLINE void graphiti_bounds_2d_extend_pt(GraphitiBounds2D* bounds,
                                                  GraphitiPoint2D pt)
{
    bounds->min.x = GRAPHITI_MIN(bounds->min.x, pt.x);
    bounds->min.y = GRAPHITI_MIN(bounds->min.y, pt.y);
    bounds->max.x = GRAPHITI_MAX(bounds->max.x, pt.x);
    bounds->max.y = GRAPHITI_MAX(bounds->max.y, pt.y);
}

GRAPHITI_INLINE void graphiti_bounds_2d_extend_bounds(GraphitiBounds2D* bounds,
                                                      GraphitiBounds2D* other)
{
    bounds->min.x = GRAPHITI_MIN(bounds->min.x, other->min.x);
    bounds->min.y = GRAPHITI_MIN(bounds->min.y, other->min.y);
    bounds->max.x = GRAPHITI_MAX(bounds->max.x, other->max.x);
    bounds->max.y = GRAPHITI_MAX(bounds->max.y, other->max.y);
}

/* Node */

typedef enum GraphitiNodeFlag
{
    GraphitiNodeFlag_OwnsContent = 0x1,
    GraphitiNodeFlag_Sorted = 0x2,
} GraphitiNodeFlag;

struct GraphitiNode
{
    char* content;
    u64 content_sz;

    u64 id;

    /*
     * Width and height of the text content to display
     * The height will be calculated by the number of line returns
     * If the width is too large for the layout, a new width will be calculated
     * by the layout engine and the text will be wrapped
     */
    u32 content_width;
    u32 content_height;

    GraphitiNodeID inputs[GRAPHITI_MAX_INPUTS];
    GraphitiNodeID outputs[GRAPHITI_MAX_OUTPUTS];

    u8 num_inputs;
    u8 num_outputs;

    GraphitiPoint2D pos;
    GraphitiBounds2D bounds;

    u32 level; /* Level in vertical layout */
    u32 rank; /* Rank in horizontal layout */

    GraphitiNodeFlag flags;
};

GRAPHITI_INLINE void graphiti_node_set_pos(GraphitiNode* node, u32 x, u32 y)
{
    node->pos.x = x;
    node->pos.y = y;
}

GRAPHITI_INLINE void graphiti_node_set_bounds(GraphitiNode* node, u32 min_x, u32 min_y, u32 max_x, u32 max_y)
{
    node->bounds.min.x = min_x;
    node->bounds.min.y = min_y;
    node->bounds.max.x = max_x;
    node->bounds.max.y = max_y;
}

GRAPHITI_INLINE u32 graphiti_node_get_width(GraphitiNode* node)
{
    return node->bounds.max.x - node->bounds.min.x;
}

GRAPHITI_INLINE u32 graphiti_node_get_height(GraphitiNode* node)
{
    return node->bounds.max.y - node->bounds.min.y;
}

GRAPHITI_INLINE u32 graphiti_node_get_input_x(GraphitiNode* node, u8 input)
{
    u32 width = graphiti_node_get_width(node);

    return node->pos.x + (u32)((double)width * ((double)input + 1) / (double)node->num_inputs) / 2;
}

GRAPHITI_INLINE u32 graphiti_node_get_inputs_y(GraphitiNode* node)
{
    return node->pos.y;
}

GRAPHITI_INLINE u32 graphiti_node_get_output_x(GraphitiNode* node, u8 output)
{
    u32 width = graphiti_node_get_width(node);

    return node->pos.x + (u32)((double)width * ((double)output + 1) / (double)node->num_outputs) / 2;
}

GRAPHITI_INLINE u32 graphiti_node_get_outputs_y(GraphitiNode* node)
{
    return node->pos.y + graphiti_node_get_height(node) - 1;
}

typedef enum GraphitiNodeInfoFlag
{
    GraphitiNodeInfoFlag_Out = 0x1,
} GraphitiNodeInfoFlag;

typedef struct GraphitiNodeInfo
{
    u64 id;
    u32 flags;
    u32 num_inputs;
} GraphitiNodeInfo;

/* Graph */

struct GraphitiGraph
{
    GraphitiNode* nodes;
    u64 count;
    u64 capacity;

    u32 width;
    u32 height;
};

/*
 *
 */
void graphiti_node_calculate_bounds(GraphitiNode* node,
                                    u32 max_width);

/*
 *
 */
GraphitiNode** graphiti_sort_graph_topo(GraphitiGraph* graph,
                                        u32* num_levels,
                                        u32* max_num_ranks);

/*
 *
 */
void graphiti_layout_graph(GraphitiGraph* graph,
                           GraphitiOptions* options);

/*
 *
 */
void graphiti_print_ascii(GraphitiGraph* graph);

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
    options->pack = GraphitiPack_Tight;
}

GraphitiGraph* graphiti_new_graph(void)
{
    GraphitiGraph* graph = (GraphitiGraph*)malloc(sizeof(GraphitiGraph));

    if(graph == NULL)
    {
        GRAPHITI_ERR("Cannot allocate memory for graph\n");
        return NULL;
    }

    graph->nodes = (GraphitiNode*)malloc(GRAPHITI_GRAPH_INITIAL_CAPACITY * sizeof(GraphitiNode));

    if(graph->nodes == NULL)
    {
        GRAPHITI_ERR("Cannot allocate memory for nodes\n");
        free(graph);
        return NULL;
    }

    graph->count = 0;
    graph->capacity = GRAPHITI_GRAPH_INITIAL_CAPACITY;

    GRAPHITI_DBG("Created new graph (capacity: %zu)\n", graph->capacity);

    return graph;
}

void graphiti_delete_graph(GraphitiGraph* graph)
{
    GRAPHITI_ASSERT(graph != NULL, "graph is NULL");

    if(graph->nodes != NULL)
    {
        for(u64 i = 0; i < graph->count; i++)
        {
            GraphitiNode* node = &graph->nodes[i];

            if(node->flags & GraphitiNodeFlag_OwnsContent)
                free(node->content);
        }

        free(graph->nodes);
    }

    free(graph);

    GRAPHITI_DBG("Deleted graph\n");
}

GraphitiNodeID graphiti_add_node(GraphitiGraph* graph,
                                 const char* content,
                                 size_t content_sz,
                                 bool copy_content)
{
    if(graph->count == graph->capacity)
    {
        u64 new_capacity = (u64)((double)graph->capacity * GRAPHITI_GOLDEN_RATIO);

        GraphitiNode* new_nodes = realloc(graph->nodes, new_capacity);

        if(new_nodes == NULL)
        {
            GRAPHITI_ERR("Cannot reallocate memory to add a new node");
            return GRAPHITI_INVALID_NODE_ID;
        }

        graph->nodes = new_nodes;
        graph->capacity = new_capacity;
    }

    GraphitiNode* node = &graph->nodes[graph->count];
    memset(node, 0, sizeof(GraphitiNode));

    if(copy_content)
    {
        node->content = (char*)malloc(content_sz * sizeof(char));

        if(node->content == NULL)
        {
            GRAPHITI_ERR("Cannot allocate memory to copy node content");
            return GRAPHITI_INVALID_NODE_ID;
        }

        memcpy(node->content, content, content_sz * sizeof(char));

        node->flags |= GraphitiNodeFlag_OwnsContent;
    }
    else
    {
        node->content = (char*)content;
        node->flags &= ~GraphitiNodeFlag_OwnsContent;
    }

    node->content_sz = (u64)content_sz;

    graphiti_node_calculate_bounds(node, GRAPHITI_CONTENT_NO_WRAP);

    node->id = graph->count;

    GRAPHITI_DBG("Added new node (id: %zu, content_sz: %zu)\n",
                 node->id,
                 node->content_sz);

    return graph->count++;
}

bool graphiti_connect_nodes(GraphitiGraph* graph,
                            GraphitiNodeID out,
                            GraphitiNodeID in)
{
    if(out >= graph->count || in >= graph->count)
    {
        GRAPHITI_ASSERT(0, "invalid node id");
        return false;
    }

    GraphitiNode* out_node = &graph->nodes[out];
    GraphitiNode* in_node = &graph->nodes[in];

    if(out_node->num_outputs >= (u8)GRAPHITI_MAX_OUTPUTS)
    {
        GRAPHITI_ASSERT(0, "number of outputs exceed constant GRAPHITI_MAX_OUTPUTS");
        return false;
    }

    if(in_node->num_inputs >= (u8)GRAPHITI_MAX_INPUTS)
    {
        GRAPHITI_ASSERT(0, "number of inputs exceed constant GRAPHITI_MAX_INPUTS");
        return false;
    }

    out_node->outputs[out_node->num_outputs++] = in;
    in_node->inputs[in_node->num_inputs++] = out;

    GRAPHITI_DBG("Connected nodes: %zu -> %zu\n", out, in);

    return true;
}

void graphiti_print_graph(GraphitiGraph* graph,
                          GraphitiOptions* options)
{
    GRAPHITI_ASSERT(graph != NULL, "graph is NULL");
    GRAPHITI_ASSERT(graph->nodes != NULL, "graph has no nodes");

    if(graph == NULL ||
       graph->nodes == NULL ||
       options->max_width == 0)
        return;

    graphiti_layout_graph(graph, options);

    graphiti_print_ascii(graph);
}

/*****************************/
/* Internals implementations */

void graphiti_node_calculate_bounds(GraphitiNode* node, u32 max_width)
{
    u32 max_content_width = max_width == GRAPHITI_CONTENT_NO_WRAP ? 0 :
                                                                    max_width;
    u32 content_width = 0;
    u32 content_height = 1;

    for(u64 i = 0; i < node->content_sz; i++)
    {
        if(node->content[i] == '\n')
        {
            max_content_width = content_width > max_content_width ?
                                content_width :
                                max_content_width;
            content_width = 0;
            content_height++;
        }
        else if(content_width == max_width)
        {
            content_width = 0;
            content_height++;
        }
        else
        {
            content_width++;
        }
    }

    max_content_width = content_width > max_content_width ?
                        content_width :
                        max_content_width;

    node->content_height = content_height;
    node->content_width = max_content_width;

    node->bounds.min.x = 0;
    node->bounds.min.y = 0;
    node->bounds.max.x = max_content_width + GRAPHITI_NODE_WIDTH;
    node->bounds.max.y = content_height + GRAPHITI_NODE_HEIGHT;
}

GraphitiNode** graphiti_sort_graph_topo(GraphitiGraph* graph,
                                        u32* num_levels,
                                        u32* num_ranks)
{
    GRAPHITI_DBG("Starting topological sort\n");

    GRAPHITI_SQ_NEW(GraphitiNodeInfo*, info_queue, graph->count);

    *num_levels = 0;
    *num_ranks = 0;

    GraphitiNodeInfo* info = (GraphitiNodeInfo*)malloc(graph->count * sizeof(GraphitiNodeInfo));

    if(info == NULL)
    {
        GRAPHITI_ERR("Cannot allocate memory for graph topo sorting info");

        return NULL;
    }

    /*
     * TODO: maybe find a better estimation of the number of ranks.
     * For now assume one per node.
     * Would be better to avoid allocating too much on the stack
     */
    u32* ranks = (u32*)GRAPHITI_ALLOCA(graph->count * sizeof(u32));
    memset(ranks, 0, graph->count * sizeof(u32));

    for(u64 i = 0; i < graph->count; i++)
    {
        GraphitiNode* current_node = &graph->nodes[i];

        info[i].id = i;
        info[i].num_inputs = current_node->num_inputs;
        info[i].flags = 0;

        if(info[i].num_inputs == 0)
        {
            info[i].flags |= GraphitiNodeInfoFlag_Out;
            GRAPHITI_SQ_PUSH(info_queue, &info[i]);
            current_node->level = 0;
            current_node->rank = ranks[current_node->level]++;
        }
    }

    GraphitiNode** sorted_nodes = (GraphitiNode**)malloc(graph->count * sizeof(GraphitiNode*));
    u64 sorted_nodes_count = 0;
    u32 max_level = 0;
    u32 max_rank = 0;

    while(!GRAPHITI_SQ_IS_EMPTY(info_queue))
    {
        GraphitiNodeInfo* current_info = GRAPHITI_SQ_POPLEFT(info_queue);
        GraphitiNode* current_node = &graph->nodes[current_info->id];

        sorted_nodes[sorted_nodes_count++] = current_node;

        max_level = current_node->level > max_level ? current_node->level : max_level;
        max_rank = current_node->rank > max_rank ? current_node->rank : max_rank;

        for(u8 i = 0; i < current_node->num_outputs; i++)
        {
            GraphitiNodeID output_id = current_node->outputs[i];
            GraphitiNodeInfo* current_output_info = &info[output_id];
            GraphitiNode* current_output_node = &graph->nodes[output_id];

            if(--current_output_info->num_inputs == 0)
            {
                current_output_info->flags |= GraphitiNodeInfoFlag_Out;
                GRAPHITI_SQ_PUSH(info_queue, current_output_info);
                current_output_node->level = current_node->level + 1;
                current_output_node->rank = ranks[current_output_node->level]++;
            }
        }
    }

    *num_levels = max_level + 1;
    *num_ranks = max_rank + 1;

    free(info);

    if(sorted_nodes_count != graph->count)
    {
        GRAPHITI_ERR("Error while sorting nodes, there is probably a cycle");
        free(sorted_nodes);
        return NULL;
    }

    GRAPHITI_DBG("Finished topological sort\n");

    return sorted_nodes;
}

void graphiti_layout_graph(GraphitiGraph* graph, GraphitiOptions* options)
{
    GRAPHITI_DBG("Starting graph layout\n");

    u32 num_levels = 0;
    u32 num_ranks = 0;

    GraphitiNode** sorted_nodes = graphiti_sort_graph_topo(graph,
                                                           &num_levels,
                                                           &num_ranks);

    if(sorted_nodes == NULL)
        return;

    u64 grid_sz = num_levels * num_ranks * sizeof(GraphitiNode*);
    GraphitiNode** grid;

    if(grid_sz > GRAPHITI_ALLOCA_MAX_SZ)
        grid = (GraphitiNode**)malloc(grid_sz);
    else
        grid = GRAPHITI_ALLOCA(grid_sz);

    if(grid == NULL)
    {
        GRAPHITI_ERR("Cannot allocate memory for the layout grid");
        free(sorted_nodes);
        return;
    }

    memset(grid, 0, grid_sz);

    u32* levels_height = GRAPHITI_ALLOCA(num_levels * sizeof(u32));
    memset(levels_height, 0, num_levels * sizeof(u32));
    u32* ranks_width = GRAPHITI_ALLOCA(num_levels * sizeof(u32));
    memset(ranks_width, 0, num_levels * sizeof(u32));

    for(u64 i = 0; i < graph->count; i++)
    {
        GraphitiNode* node = sorted_nodes[i];
        u32 grid_position = node->level * num_ranks + node->rank;

        grid[grid_position] = node;

        levels_height[node->level] = GRAPHITI_MAX(graphiti_node_get_height(node),
                                                  levels_height[node->level]);
        ranks_width[node->level] += graphiti_node_get_width(node) +
                                    options->x_spacing;
    }

    /* First we calculate and arrange width per level */
    u32 max_rank_width = 0;

    for(u32 i = 0; i < num_levels; i++)
    {
        ranks_width[i] -= options->x_spacing;

        if(ranks_width[i] > options->max_width)
        {
            ranks_width[i] = options->max_width;

            u32 num_nodes = 0;

            for(u32 j = 0; j < num_ranks; j++)
                num_nodes += (u32)(grid[i * num_ranks + j] != NULL);

            u32 max_per_node_width = ranks_width[i] / num_nodes;

            for(u32 j = 0; j < num_ranks; j++)
            {
                GraphitiNode* current_node = grid[i * num_ranks + j];

                if(current_node == NULL)
                    continue;

                graphiti_node_calculate_bounds(current_node, (u64)max_per_node_width);
            }
        }

        max_rank_width = GRAPHITI_MAX(max_rank_width, ranks_width[i]);

        u32 max_level_height = 0;

        for(u32 j = 0; j < num_ranks; j++)
        {
            GraphitiNode* current_node = grid[i * num_ranks + j];

            if(current_node == NULL)
                continue;

            max_level_height = GRAPHITI_MAX(max_level_height,
                                            graphiti_node_get_height(current_node));
        }

        levels_height[i] = max_level_height;
    }

    /* Then we position nodes according to the user's alignment option */
    u32 y = options->y_padding;
    u32 total_width = 0;

    for(u32 i = 0; i < num_levels; i++)
    {
        u32 x = options->x_padding;

        switch(options->alignment)
        {
            case GraphitiAlign_Center:
                x += (max_rank_width - ranks_width[i]) / 2;
                break;
            case GraphitiAlign_Left:
                /* Nothing to do */
                break;
            case GraphitiAlign_Right:
                x += (max_rank_width - ranks_width[i]);
                break;
        }

        for(u32 j = 0; j < num_ranks; j++)
        {
            GraphitiNode* current_node = grid[i * num_ranks + j];

            if(current_node == NULL)
                continue;

            graphiti_node_set_pos(current_node, x, y);

            x += graphiti_node_get_width(current_node) + options->x_spacing;
        }

        y += levels_height[i];

        if(i < (num_levels - 1))
            y += options->y_spacing;

        total_width = GRAPHITI_MAX(x, total_width);
    }

    graph->height = y + options->y_padding;
    graph->width = total_width + options->x_padding;

    if(grid_sz > GRAPHITI_ALLOCA_MAX_SZ)
        free(grid);

    free(sorted_nodes);

    GRAPHITI_DBG("Finished graph layout\n");
    GRAPHITI_DBG("Layout width: %u, height: %u\n", graph->width, graph->height);
}

void graphiti_print_ascii(GraphitiGraph* graph)
{
    u32 canvas_sz = graph->width * graph->height;

    char* canvas = (char*)malloc(canvas_sz * sizeof(char));

#define DRAW_AT(x, y, c) canvas[(y) * graph->width + (x)] = (c)

    if(canvas == NULL)
    {
        GRAPHITI_ERR("Cannot allocate memory for drawing canvas");
        return;
    }

    memset(canvas, ' ', canvas_sz * sizeof(char));

    for(u64 i = 0; i < graph->count; i++)
    {
        /* Draw node */
        GraphitiNode* current = &graph->nodes[i];

        u32 x = current->pos.x;
        u32 y = current->pos.y;

        u32 width = graphiti_node_get_width(current);
        u32 height = graphiti_node_get_height(current);

        DRAW_AT(x, y, '+');

        for(u32 j = 1; j < width - 1; j++)
            DRAW_AT(x + j, y, '-');

        DRAW_AT(x + width - 1, y, '+');

        for(u32 j = 1; j < height - 1; j++)
            DRAW_AT(x, y + j, '|');

        DRAW_AT(x, y + height - 1, '+');

        for(u32 j = 1; j < width - 1; j++)
            DRAW_AT(x + j, y + height - 1, '-');

        DRAW_AT(x + width - 1, y + height - 1, '+');

        for(u32 j = 1; j < height - 1; j++)
            DRAW_AT(x + width - 1, y + j, '|');

        for(u32 j = 0; j < current->content_height; j++)
        {
            u32 skip_first = (u32)(current->content[current->content_width * j] == '\n');

            for(u32 k = skip_first; k < (current->content_width + skip_first); k++)
            {
                char c = current->content[current->content_width * j + k];

                DRAW_AT(x + 1 + k - skip_first, y + 1 + j, c);
            }
        }

        u32 inputs_y = graphiti_node_get_inputs_y(current);

        for(u8 j = 0; j < current->num_inputs; j++)
        {
            u32 input_x = graphiti_node_get_input_x(current, j);
            DRAW_AT(input_x, inputs_y, 'v');
        }

        u32 outputs_y = graphiti_node_get_outputs_y(current);

        for(u8 j = 0; j < current->num_outputs; j++)
        {
            u32 output_x = graphiti_node_get_output_x(current, j);
            DRAW_AT(output_x, outputs_y, 'v');

            /* Draw output connections */
            GraphitiNode* out_node = &graph->nodes[current->outputs[j]];

            u8 input = 0;

            for(u8 k = 0; k < out_node->num_inputs; k++)
            {
                if(current->id == out_node->inputs[k])
                {
                    input = k;
                    break;
                }
            }

            u32 input_x = graphiti_node_get_input_x(out_node, input);
            u32 y_dist = graphiti_node_get_inputs_y(out_node) - outputs_y;

            if(output_x == input_x)
            {
                for(u32 yy = 1; yy < y_dist; yy++)
                    DRAW_AT(input_x, outputs_y + yy, '|');
            }
        }
    }

    /* Print the graph */
    for(u32 y = 0; y < graph->height; y++)
    {
        char* current = canvas + (y * graph->width);
        printf("%.*s\n", graph->width, current);
    }

    free(canvas);

#undef DRAW_AT

}

#endif /* defined(GRAPHITI_IMPLEMENTATION) */

#endif /* !defined(__GRAPHITI_HEADER) */
