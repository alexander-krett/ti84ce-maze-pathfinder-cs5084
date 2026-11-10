#ifndef PATHFIND_MINHEAP_H
#define PATHFIND_MINHEAP_H

#include "types.h"

#define HEAP_CAPACITY GRID_NUM_CELLS

typedef struct {
    uint16_t node;
    uint32_t key;
} heap_node_t;

typedef struct {
    heap_node_t data[HEAP_CAPACITY];
    int16_t pos[HEAP_CAPACITY];
    uint16_t size;
} min_heap_t;

void heap_init(min_heap_t *heap);
bool heap_push(min_heap_t *heap, uint16_t node, uint32_t key);
bool heap_pop_min(min_heap_t *heap, uint16_t *node_out, uint32_t *key_out);
bool heap_decrease_key(min_heap_t *heap, uint16_t node, uint32_t new_key);
bool heap_contains(const min_heap_t *heap, uint16_t node);
bool heap_is_empty(const min_heap_t *heap);
uint16_t heap_size(const min_heap_t *heap);

#endif /* PATHFIND_MINHEAP_H */
