#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/*
Set of available
add into set
remove from set
in_set

*/

typedef struct {
	uint8_t * memory;
	size_t * available_stack;
	size_t stack_head;
	size_t elem_size;
	size_t capacity;
} Pool; 

Pool pool_init(size_t elem_size, size_t capacity) {
	Pool pool = {
		.memory = calloc(1, capacity * elem_size + sizeof(size_t)*pool.capacity),
		.elem_size = elem_size,
		.capacity = capacity,
		.stack_head = 0,
	};

	// Set all as available
	
	pool.available_stack = (size_t *)pool.memory;
	for (size_t i = 0; i < pool.capacity; i += 1) {
		pool.available_stack[i] = i;
	}
	
	return pool;
}

void * pool_alloc(Pool pool[static 1]) {
	// look for an available index
	size_t available = pool->stack_head;
	pool->stack_head += 1;

	if (available > pool->capacity) {
		fprintf(stderr, "[ERROR] Capacity Reached. Capacity: %zu", pool->capacity);
		exit(0);
	}
	
	// calculate address
	void * address = &pool->memory[available * pool->capacity + pool->capacity * sizeof(*pool->available_stack)];
	return address;
}

void pool_free(Pool pool[static 1], void * ptr) {
	uintptr_t address = (uintptr_t)ptr;
	
	if (address < (uintptr_t)pool->memory || address > (uintptr_t)pool->memory + sizeof(*pool->available_stack)*pool->capacity + pool->capacity * pool->elem_size) {
		fprintf(stderr, "[ERROR] The address of the element to be free is invalid.\n"
		                "Address: %p, Expected: [%p - %p]", address, pool->memory, pool->memory + sizeof(*pool->available_stack) * pool->capacity + pool->capacity * pool->elem_size);
		exit(0);
	}
	
	// calculate index from address
	size_t index = (address - (uintptr_t) pool->memory - pool->capacity * sizeof(*pool->available_stack)) / pool->elem_size;
	
	// set it available
	pool->stack_head -= 1;
	pool->available_stack[pool->stack_head] = index;

	
	// zero it
	
	uint8_t * elem_address = (uint8_t *)ptr;
	
	for(size_t i = 0; i < pool->elem_size; i += 1) {
		elem_address[i] = 0;
	}
}

void pool_free_all(Pool pool[static 1]) {
	free(pool->memory);
	*pool = (Pool){};
}

void pool_reset(Pool pool[static 1]) {
	// zero the whole memory
	size_t end = pool->capacity * sizeof(*pool->available_stack) + pool->capacity * pool->elem_size;
	for (size_t i = 0; i < end; i += 1) {
		pool->memory[i] = 0;
	}
	// populate stack
	
	for (size_t i = 0; i < pool->capacity; i += 1) {
		pool->available_stack[i] = i;
	}
}

void pool_print(Pool pool) {
	printf("Available indexes: ");
	for (size_t i = pool.stack_head; i < pool.capacity; i += 1) {
			printf("%zu ", pool.available_stack[i]);
	}
	putchar('\n');
}

int main(void) {
	Pool pool = pool_init(sizeof(int), 5);
	pool_print(pool);
	
	int * i0 = pool_alloc(&pool);
	pool_print(pool);

	int * i1 = pool_alloc(&pool);
	pool_print(pool);
	
	int * i2 = pool_alloc(&pool);
	pool_print(pool);
	
	pool_free(&pool, i1);
	pool_print(pool);
	
	int * i3 = pool_alloc(&pool);
	pool_print(pool);
	
	pool_free(&pool, i0);
	pool_print(pool);
	
	pool_free(&pool, i2);
	pool_print(pool);
	
	i1 = pool_alloc(&pool);
	pool_print(pool);
	
}
