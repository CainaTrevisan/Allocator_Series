/* 
 * An Arena is just a region of memory and fields to manage it.
 * The whole idea is that memory for 'objects' is centralized. 
 * Instead of directly allocating and freeing memory every time an object is
 * initialized or destroyed we factor all of that into a centralized system.
 * As a result, all memory related code is in a single place which means
 * bugs are easy to find and code is generally easier to understand.
 * Also, this is cache friendly and, therefore, fast.
 *
 * There's many other benefits like being able to be more explicit about how
 * memory should be handled such as when it should be allocated and freed.
 */

#include <stdio.h>
#include <inttypes.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>

typedef uint8_t byte;

// In this implementation an arena is a pointer to an area of memory (memory),
// the number of bytes that are currently in use (occupied) and
// the total allocated area in bytes (capacity)
typedef struct Arena {
    uintptr_t occupied;
    uintptr_t capacity;
    byte * memory;
} Arena;

Arena  arena_init  (void);
void * arena_alloc (Arena * arena, uintptr_t size);
void   arena_free  (Arena * arena);
void   arena_reset (Arena * arena);
void   arena_print (Arena   arena);
void   arena_grow  (Arena * arena, uintptr_t size);

static inline bool is_power_of_two(uintptr_t n) {
    return (n & (n-1)) == 0;
}

static uintptr_t next_power_of_two(uintptr_t n) {
    return 1 << (32 - __builtin_clzl(n-1)); // maybe only works for 32-bits
}

Arena arena_init(void) {
    Arena arena = { .memory   = malloc(sizeof(byte[8])),
                    .occupied = 0,
                    .capacity = 0 };
    memset(arena.memory, 0, sizeof(byte[8]));
    return arena;
}

// TODO: zero initialize newly allocated memory
void arena_grow(Arena * arena, uintptr_t size) {
    arena->capacity = next_power_of_two(size);
    void * res = realloc(arena->memory, arena->capacity);
}

static uintptr_t align(uintptr_t size) {
    enum { alignment = 2 * sizeof(void *) };
    assert(is_power_of_two(alignment));
    uintptr_t remainder = size & (alignment - 1); // faster size % alignment
    return (remainder) ? size + alignment - remainder : size;
}

void * arena_alloc(Arena * arena, uintptr_t size) {
    assert(size > 0 /* Can't allocate 0 bytes */); 
    uintptr_t old_size = arena->occupied;
    uintptr_t new_size = arena->occupied + align(size);
    if (new_size > arena->capacity) {
        arena_grow(arena, new_size);
    }
    arena->occupied = new_size;
    return &arena->memory[old_size];
}

void arena_reset(Arena * arena) {
    memset(arena->memory, 0, arena->occupied);
    arena->occupied = 0;
}

void arena_free(Arena * arena) {
    arena->occupied = 0;
    arena->capacity = 0;
    free(arena->memory);
}

void arena_print(Arena arena) {
    printf("occupied = %d, capacity = %d, memory = %p\n",
            arena.occupied, arena.capacity, arena.memory);
}

int main(void) {

    Arena arena = arena_init();
    struct { byte b[1025]; } * st[16];
    printf("%d %d\n", sizeof(st[0][0]), sizeof(void *));
    size_t size = sizeof(st) / sizeof(st[0]);

    for (size_t i = 0; i < size; ++i) {
        st[i] = arena_alloc(&arena, sizeof(st[0][0]));
        arena_print(arena);
    }

    for (size_t i = 0; i < size; ++i) {
        printf("%p %d\n", st[i], st[i]);
    }

    return 0;
}
