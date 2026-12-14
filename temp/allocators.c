
/* Allocators
 * Arena_Fixed, Arena_Growing
 * Stack_Fixed, Stack_Growing
 * Pool_Fixed,  Pool_Growing
 *
 * Ping Pong
 * Linear, Refrigerator, Scratch
 * Reference Counting, Garbage_Collector
 * */

// @TODO: name functions for each dependency 
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

// Allocator Declarations 
typedef enum {
    INIT = 0,
    ALLOCATE,
    DEALLOCATE,
    RESET,
    REALLOCATE,
} Allocator_Mode;

typedef void * (*Allocator)(Allocator_Mode mode, size_t size, void * data);

#ifndef NO_SHORT_ALLOCATOR_FUNCTIONS
dealloc    (allocator)             ( allocator(DEALLOCATE,    0, NULL) )
#define resetalloc (allocator)             ( allocator(RESET,         0, NULL) )
#define alloc      (allocator, size)       ( allocator(ALLOCATE,   size, NULL) )
#define initalloc  (allocator, size)       ( allocator(INIT,       size, NULL) )
#define realloc    (allocator, data, size) ( allocator(REALLOCATE, size, data) )
#endif

// @TODO: use mimalloc instead of libc malloc
void * default_allocator(Allocator_Mode mode, size_t size, void * data) {
    switch(mode) {
      case ALLOCATE:
        return malloc(size);
      case REALLOCATE:
        return realloc(data, size);
      case DEALLOCATE:
        free(data);
        return NULL;
      case RESET:
        return memset(data, 0, size);
    default: 
        return NULL;
    }
}

// TODO: replace malloc with syscalls to brk
// Custom Arena Allocator implemementation
//

size_t next_power_of_two(size_t n) {
    n--;
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    return n + 1;
}

typedef struct Arena {
    size_t capacity;
    size_t occuppied;
    void data[];
} Arena;

void * arena_allocator(Const Allocator_Mode mode, const size_t size, void * data) {
    static Arena arena;

    switch (mode) {
      
      case INIT: {
        arena.capacity = size;
        arena.occupied = 0;
        arena.data = malloc(size);
        return * arena;
      }
      
      case ALLOCATE: {
        if (arena.occupied >= arena.capacity) {
            arena.capacity = next_power_of_two(arena.capacity + size);
            arena.data = realloc(arena.data, arena.capacity);
        }
        void * address = &arena.data[arena.occupied];
        arena.occupied += size; 
        return address;
      }

      case RESET: {
        memset(arena.data, 0, arena.occupied);
        arena.occupied = 0;
        return arena.data;
      }

      case DEALLOCATE: {
        free(arena.data);
      }

      default:
        fprintf(stderr, "WARNING: Allocator_Mode %d is not supported.\n"
                        "Allocator_Mode must be a value between 0 and 3.\n");
    }
}

// Custom Pool Allocator implemementation
// 
typedef struct Pool_Info {
    size_t capacity;
    size_t elem_size;
} Pool_Info;

void * pool_allocator(const Allocator_Mode mode, const size_t size, void * data) {
    enum {POOL_INIT_CAPACITY = 32};
    Pool_Info * info = __context->allocator_data;
    typedef struct { bool occupied; uint8_t elem[info->elem_size]; } Pool_Slot;
    uint8_t * address; 

    switch (mode) {
    case ALLOCATE: {
        if (info->capacity == 0) {
            info->capacity = POOL_INIT_CAPACITY;
            __context->data = malloc(info->capacity * sizeof(Pool_Slot));
            address = __context->data;
            ((Pool_Slot *)address)->occupied = true;
            return ((Pool_Slot *)address)->elem;
        } 
        address = __context->data;
        for (size_t i = 0; i < info->capacity; ++i) {
            Pool_Slot * iter = (Pool_Slot *) (address + i * info->elem_size); 
            if (!iter->occupied) {
                iter->occupied = true;
                return iter->elem;
            }
        }
        info->capacity *= 2;
        __context->data = realloc(__context->data, info->capacity * sizeof(Pool_Slot));
        address = __context->data;
        Pool_Slot * slot = (Pool_Slot *)(address + info->capacity * sizeof(Pool_Slot));
        slot->occupied = true;
        return slot->elem;
    }

    case DEALLOCATE: {
        address = __context->data;
        uint8_t * slot_address = (uint8_t *) address - (uintptr_t) ((Pool_Slot *)0)->elem;
        Pool_Slot * slot = (Pool_Slot *) slot_address;
        slot->occupied = false;
        return data;
    }

    case RESET: {
        address = __context->data;
        for(size_t i = 0; i < info->capacity; ++i) {
            uint8_t * iter = address + i * info->elem_size;
            ((Pool_Slot *)iter)->occupied = false;
        }
        return address;
    }

    default:
        puts("not supported");
        return NULL;
    }
}

// Test
void test() {
    int * n = allocate(sizeof(n));
    *n = 5;
    printf("%d\n", *n);

    reset(sizeof(n), n);
    printf("%d\n", *n);

    reallocate(2 * sizeof(n), n);
    *(n+1) = 13; 
    printf("%d\n", *(n+1));
    deallocate(n);
    putchar('\n');
}

int main(void) {
    Allocator arena = arena_allocator;
    allocate(arena, 10);



}
