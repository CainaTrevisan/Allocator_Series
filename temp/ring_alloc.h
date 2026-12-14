#ifndef RING_ALLOC_H
#define RING_ALLOC_H

#include <stdint.h>
#include <windows.h>

#define ALLOC_IMPLEMENTATION
#include "alloc.h"

#define RING_CAPACITY 32 * 1024 // 32KB

typedef struct {
  uint8_t * memory;
  size_t occupied;
  size_t capacity;
} Ring_Alloc;

#ifdef RING_ALLOC_IMPLEMENTATION

void * mem_reserve_and_commit(size_t size) {
  return VirtualAlloc(NULL, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
}

void * ring_alloc(Ring_Alloc ring[static 1], size_t size) {
  if (!ring->memory) {
    ring->capacity = (ring->capacity) ? ring->capacity : RING_CAPACITY;
    ring->memory = mem_reserve_and_commit(ring->capacity);
  }
  
  size_t new_size = (ring->occupied + size);
  new_size *= new_size < ring->capacity;
  uint8_t * address = &ring->memory[ring->occupied];
  ring->occupied = new_size;
  return address;
}

void ring_clear(Ring_Alloc ring[static 1]) {
  mem_set(ring->memory, 0, ring->occupied);
  ring->occupied = 0;
}

void ring_free(Ring_Alloc ring[static 1]) {
  mem_free(ring->memory);
  *ring = (Ring_Alloc){0};
}

#endif // RING_ALLOC_IMPLEMENTATION
#endif // RING_ALLOC_H
