#include "../inc/os_api.h"
#define HEAP_SIZE 4096

typedef struct block_header {
    size_t size;
    uint8_t is_free;
    struct block_header *next;
} block_header_t;

static uint8_t heap_area[HEAP_SIZE] __attribute__((aligned(8)));
static block_header_t *free_list = 0;

void heap_init(void) {
    free_list = (block_header_t *)heap_area;
    free_list->size = HEAP_SIZE - sizeof(block_header_t);
    free_list->is_free = 1;
    free_list->next = 0;
}

void *os_malloc(size_t size) {
    if (size == 0) return 0;
    size = (size + 3U) & ~3U;
    __asm volatile ("cpsid i");
    block_header_t *curr = free_list;
    while (curr) {
        if (curr->is_free && curr->size >= size) {
            if (curr->size > size + sizeof(block_header_t) + 8) {
                block_header_t *nb = (block_header_t *)((uint8_t *)curr + sizeof(block_header_t) + size);
                nb->size = curr->size - size - sizeof(block_header_t);
                nb->is_free = 1;
                nb->next = curr->next;
                curr->size = size;
                curr->next = nb;
            }
            curr->is_free = 0;
            __asm volatile ("cpsie i");
            return (void *)((uint8_t *)curr + sizeof(block_header_t));
        }
        curr = curr->next;
    }
    __asm volatile ("cpsie i");
    return 0;
}

void os_free(void *ptr) {
    if (!ptr) return;
    __asm volatile ("cpsid i");
    block_header_t *block = (block_header_t *)((uint8_t *)ptr - sizeof(block_header_t));
    block->is_free = 1;
    block_header_t *curr = free_list;
    while (curr && curr->next) {
        if (curr->is_free && curr->next->is_free) {
            curr->size += sizeof(block_header_t) + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
    __asm volatile ("cpsie i");
}

void heap_get_stats(uint32_t *total, uint32_t *used, uint32_t *free_bytes, uint32_t *blocks) {
    *total = HEAP_SIZE; *used = 0; *free_bytes = 0; *blocks = 0;
    block_header_t *curr = free_list;
    while (curr) {
        (*blocks)++;
        if (curr->is_free) *free_bytes += curr->size;
        else               *used += curr->size + sizeof(block_header_t);
        curr = curr->next;
    }
}
