
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
	uint64_t * data;
	size_t   length;
} Bitset;

/*

1000 / 64
*/

Bitset bitset_make(size_t length) {
	Bitset set = {};
	size_t type_size_in_bits = sizeof(set.data[0]) * 8;
	set.length = length / type_size_in_bits + 1 * length % type_size_in_bits; 
	set.data = calloc(1, set.length);
	return set;
}

void bitset_clearall(Bitset set[static 1]) {
	for (size_t i = 0; i < set->length; i += 1) {
		set->data[i] = 0;
	}
}

#define NOT_IN_BITSET ((uint64_t)~0)

size_t bitset_pop(Bitset set[static 1]) {
	size_t type_size_in_bits = sizeof(set->data[0]) * 8;
	size_t available_index = type_size_in_bits;
	
	for (size_t i = 0; i < set->length; i += 1) {
		available_index = __builtin_ctzll(~set->data[i]);
		if (available_index < type_size_in_bits) {
			return available_index;
		}
	}
	
	return NOT_IN_BITSET;
}

void bitset_push(Bitset set[static 1], size_t index) {
	size_t type_size_in_bits = sizeof(set->data[0]) * 8;
	size_t outer_index = index / type_size_in_bits; 
	size_t inner_index = index % type_size_in_bits; 
	set->data[outer_index] &= ~(1 << inner_index);
}

typedef struct {
	uint8_t * memory;
	Bitset occupied;
	size_t elem_size;
	size_t capacity;
} Pool; 

Pool pool_init(size_t elem_size, size_t capacity) {
	Pool pool = {
		.memory = calloc(1, capacity * elem_size),
		.elem_size = elem_size,
		.capacity = capacity,
		.occupied = bitset_make(capacity),
	};

	return pool;
}

void * pool_alloc(Pool pool[static 1]) {
	// look for an available index
	// size_t available = bitset_count_trailing_zeros(~pool->occupied);
	// pool->occupied |= 1 << available; 

	size_t available = bitset_pop(&pool->occupied);

	if (available == NOT_IN_BITSET) {
		fprintf(stderr, "[ERROR] Capacity Reached. Capacity: %zu", pool->capacity);
		exit(0);
	}
	
	// calculate address
	void * address = &pool->memory[available * pool->elem_size];
	return address;
}

void pool_free(Pool pool[static 1], void * ptr) {
	uintptr_t address = (uintptr_t)ptr;
	
	if (address < (uintptr_t)pool->memory || address > (uintptr_t)pool->memory + pool->elem_size * pool->capacity) {
		fprintf(stderr, "[ERROR] The address of the element to be free is invalid.\n"
		                "Address: %p, Expected: [%p - %p]", address, pool->memory, pool->memory + pool->capacity * pool->elem_size);
		exit(0);
	}
	
	// calculate index from address
	size_t index = (address - (uintptr_t)pool->memory) / pool->elem_size;
	
	// set it available
	// pool->occupied &= ~(1 << index); 
	bitset_push(&pool->occupied, index);
	
	// zero it
	uint8_t * elem_address = (uint8_t *)ptr;
	for(size_t i = 0; i < pool->elem_size; i += 1) {
		elem_address[i] = 0;
	}
}

void pool_free_all(Pool pool[static 1]) {
	free(pool->memory);
	free(pool->occupied.data);
	*pool = (Pool){};
}

void pool_reset(Pool pool[static 1]) {
	// zero the whole memory
	size_t end = pool->capacity * pool->elem_size;
	for (size_t i = 0; i < end; i += 1) {
		pool->memory[i] = 0;
	}
	bitset_clearall(&pool->occupied);	
}

Bitset bitset_copy(Bitset source) {
	Bitset dest = bitset_make(source.length);
	for (size_t i = 0; i < source.length; i += 1) {
		dest.data[i] = source.data[i];
	}
	return dest;
}

void pool_print(Pool pool) {
	Bitset set = bitset_copy(pool.occupied);

	printf("Available: ");
	while(1) {
		size_t i = bitset_pop(&set);
		if (i == NOT_IN_BITSET) break;
		printf("%zu ", i);
	}	
	putchar('\n');
	
	free(set.data);
}

void pool_print_(Pool pool) {
	// printf("Available indexes: ");
	// uint64_t set = ~pool.occupied;
	// set &= (1 << pool.capacity) - 1;
	// while (bitset_count_ones(set)) {
	// 	size_t available = bitset_count_trailing_zeros(set);
	// 	printf("%zu ", available);
	// 	set &= ~(1 << available);
	// }
	// putchar('\n');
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
