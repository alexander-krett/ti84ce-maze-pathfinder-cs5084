#include "minheap.h"

static void swap_nodes(min_heap_t *heap, uint16_t i, uint16_t j)
{
    heap_node_t tmp = heap->data[i];
    heap->data[i] = heap->data[j];
    heap->data[j] = tmp;

    heap->pos[heap->data[i].node] = (int16_t)i;
    heap->pos[heap->data[j].node] = (int16_t)j;
}

static void sift_up(min_heap_t *heap, uint16_t idx)
{
    while (idx > 0) {
        uint16_t parent = (uint16_t)((idx - 1) / 2);
        if (heap->data[idx].key < heap->data[parent].key) {
            swap_nodes(heap, idx, parent);
            idx = parent;
        } else {
            break;
        }
    }
}

static void sift_down(min_heap_t *heap, uint16_t idx)
{
    while (true) {
        uint16_t smallest = idx;
        uint16_t left = (uint16_t)(2 * idx + 1);
        uint16_t right = (uint16_t)(2 * idx + 2);

        if (left < heap->size && heap->data[left].key < heap->data[smallest].key) {
            smallest = left;
        }
        if (right < heap->size && heap->data[right].key < heap->data[smallest].key) {
            smallest = right;
        }

        if (smallest != idx) {
            swap_nodes(heap, idx, smallest);
            idx = smallest;
        } else {
            break;
        }
    }
}

void heap_init(min_heap_t *heap)
{
    if (heap == NULL) {
        return;
    }
    heap->size = 0;
    for (uint16_t i = 0; i < HEAP_CAPACITY; i++) {
        heap->pos[i] = -1;
    }
}

bool heap_push(min_heap_t *heap, uint16_t node, uint32_t key)
{
    if (heap == NULL || node >= HEAP_CAPACITY) {
        return false;
    }

    if (heap_contains(heap, node)) {
        if (key < heap->data[heap->pos[node]].key) {
            return heap_decrease_key(heap, node, key);
        }
        return false;
    }

    if (heap->size >= HEAP_CAPACITY) {
        return false;
    }

    uint16_t idx = heap->size;
    heap->size++;
    heap->data[idx].node = node;
    heap->data[idx].key = key;
    heap->pos[node] = (int16_t)idx;

    sift_up(heap, idx);
    return true;
}

bool heap_pop_min(min_heap_t *heap, uint16_t *node_out, uint32_t *key_out)
{
    if (heap == NULL || heap->size == 0) {
        return false;
    }

    if (node_out != NULL) {
        *node_out = heap->data[0].node;
    }
    if (key_out != NULL) {
        *key_out = heap->data[0].key;
    }

    heap->pos[heap->data[0].node] = -1;
    heap->size--;

    if (heap->size > 0) {
        heap->data[0] = heap->data[heap->size];
        heap->pos[heap->data[0].node] = 0;
        sift_down(heap, 0);
    }

    return true;
}

bool heap_decrease_key(min_heap_t *heap, uint16_t node, uint32_t new_key)
{
    if (heap == NULL || node >= HEAP_CAPACITY) {
        return false;
    }

    int16_t p = heap->pos[node];
    if (p < 0 || p >= (int16_t)heap->size) {
        return false;
    }

    if (new_key >= heap->data[p].key) {
        return false;
    }

    heap->data[p].key = new_key;
    sift_up(heap, (uint16_t)p);
    return true;
}

bool heap_contains(const min_heap_t *heap, uint16_t node)
{
    if (heap == NULL || node >= HEAP_CAPACITY) {
        return false;
    }
    return (heap->pos[node] != -1);
}

bool heap_is_empty(const min_heap_t *heap)
{
    if (heap == NULL) {
        return true;
    }
    return (heap->size == 0);
}

uint16_t heap_size(const min_heap_t *heap)
{
    if (heap == NULL) {
        return 0;
    }
    return heap->size;
}
