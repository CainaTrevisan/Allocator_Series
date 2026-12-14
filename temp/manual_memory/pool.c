#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
	uint8_t * memory;
	size_t elem_size;
	size_t occupied;
	size_t capacity;
} Pool; 

Pool pool_init(size_t elem_size, size_t capacity) {
	Pool pool =  {
		.memory    = calloc(1,  capacity * elem_size),
		.elem_size = elem_size,
		.occupied  = 0,
		.capacity  = capacity,
	};
	
	return pool;
}

void * pool_alloc(Pool pool[static 1]) {
	size_t new_size = pool->occupied + 1;
	if (new_size >= pool->capacity) {
		fprintf(stderr, "[ERROR]\n");
	}
	void * address = &pool->memory[pool->occupied];
	pool->occupied = new_size;
	printf("addr: %x\n", address);
	return address;
}

void pool_free(Pool pool, void * ptr) {
	uint8_t * address = (uint8_t *) ptr;
	assert(address >= pool.memory && address <= pool.memory + pool.capacity * pool.elem_size);
	printf("%x\n", (address - pool.memory) / pool.elem_size);
}

void pool_free_all(Pool pool) {
	free(pool.memory);
}

void pool_reset(Pool pool[static 1]) {
	for (size_t i = 0; i <= pool->occupied; i+=1) {
		pool->memory[i] = 0;
	}
	pool->occupied = 0;
}

int main(void) {
	return 0;
	Pool pool = pool_init(sizeof(int), 10);
	int * i1 = pool_alloc(&pool);
	int * i2 = pool_alloc(&pool);
	int * i3 = pool_alloc(&pool);
	int * i4 = pool_alloc(&pool);
	int * i5 = pool_alloc(&pool);
	pool_free(pool, i4);
}
