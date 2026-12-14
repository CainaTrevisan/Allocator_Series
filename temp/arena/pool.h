#include <stdio.h>
#include <inttypes.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>

typedef uint8_t byte;

typedef struct Pool {
    size_t occupied;
    size_t capacity;
    size_t elem_size;
    byte * memory;
    bool * in_use;
} Pool;

static size_t next_power_of_two(size_t n) {
    return 1 << (32 - __builtin_clzl(n)); // maybe only works for 32-bits
}

Pool pool_init(size_t elem_size, size_t initial_capacity) {
    Pool pool = { 
        .memory    = malloc(elem_size * initial_capacity),
        .in_use    = malloc(sizeof(bool) * initial_capacity),
        .elem_size = elem_size,
        .occupied  = 0,
        .capacity  = initial_capacity
    };
    memset(pool.memory, 0, elem_size * initial_capacity);
    memset(pool.in_use, 0, sizeof(bool) * initial_capacity);
    return pool;
}

void pool_grow(Pool * pool) {
   size_t new_capacity = next_power_of_two(pool->capacity);
    void * res = realloc(pool->memory, new_capacity);
    res = realloc(pool->in_use, new_capacity);
    size_t new_elems_size = new_capacity - pool->capacity; 
    size_t new_region_index = pool->elem_size*(pool->capacity - 1); 
    memset(&pool->memory[new_region_index], 0, pool->elem_size * new_elems_size);
    memset(&pool->in_use[new_region_index], 0, sizeof(bool)    * new_elems_size);
    pool->capacity = new_capacity;
}

void * pool_alloc(Pool * pool) {
    if (pool->occupied >= pool->capacity) {
        pool_grow(pool);
    }
    pool->occupied++;

    for (size_t i = 0; i < pool->capacity; ++i) {
        if (!pool->in_use[i]) {
            pool->in_use[i] = true;
            return &pool->memory[i];
        }
    }

    return &pool->memory[pool->occupied - 1];
}

void pool_reset(Pool * pool) {
    memset(pool->memory, 0, pool->occupied * pool->elem_size);
    memset(pool->in_use, 0, pool->occupied * sizeof(bool));
    pool->occupied = 0;
}

void pool_free(Pool * pool, void * pool_element) {
    byte * elem_adress = (byte *) pool_element;
    printf("%p\n", elem_adress);
    size_t index = (elem_adress - pool->memory); 
    printf("%zu\n", index);
    pool->in_use[index] = false;
    memset(elem_adress, 0, pool->elem_size);
    pool->occupied--;
}

void pool_free_all(Pool * pool) {
    pool->occupied = 0;
    pool->capacity = 0;
    free(pool->memory);
    free(pool->in_use);
}

void pool_print(Pool pool) {
    printf("occupied = %d, capacity = %d, memory = %p, in_use = %p\n",
           pool.occupied, pool.capacity, pool.memory, pool.in_use);
    for (size_t i = 0; i < pool.capacity; ++i) {
        printf("[%d] = %s\n", i, (pool.in_use[i]) ? "true" : "false");
    }
    printf("\n");
}
