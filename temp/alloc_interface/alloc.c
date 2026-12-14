#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

// UTILITY FUNCTIONS
void mem_set(void * ptr_dest, int64_t value, size_t size) {
    uint8_t * dest = (uint8_t *) ptr_dest;
    for (size_t i = 0; i < size; i += 1) {
        dest[i] = value;
    }
}

void mem_copy(void * ptr_dest, void * ptr_source, size_t size) {
    
    uint8_t * dest   = (uint8_t *) ptr_dest;
    uint8_t * source = (uint8_t *) ptr_source;
    uint8_t * memory = temp_alloc(size);
    
    for (size_t i = 0; i < size; i += 1) {
        memory[i] = source[i];
    }
    
    for (size_t i = 0; i < size; i += 1) {
        dest[i] = source[i];
    }
}

typedef enum {
    STATIC_MEMORY,
    DYNAMIC_MEMORY,
    VIRTUAL_MEMORY,
    ZERO_INITIALIZE,
    
} Alloc_Options;

typedef struct {
    size_t occupied;
    size_t capacity;
    uint8_t * memory;    
} Ring_Alloc;

typedef struct {} Fixed_Alloc;
typedef struct {} Arena_Alloc;
typedef struct {} Pool_Alloc;
typedef struct {} Stack_Alloc;

void * ring_alloc  (Ring_Alloc *, size_t);
void * fixed_alloc (size_t);
void * arena_alloc (size_t);
void * pool_alloc  ();
void * stack_alloc (size_t);

void ring_clear  (Ring_Alloc *);
void fixed_clear (Fixed_Alloc *);
void arena_clear (Arena_Alloc *);
void pool_clear  (Pool_Alloc *);
void stack_clear (Stack_Alloc *);

void ring_free  (Ring_Alloc *);
void fixed_free (Fixed_Alloc *);
void arena_free (Arena_Alloc *);
void pool_free  (Pool_Alloc *);
void stack_free (Stack_Alloc *);

void * ring_alloc(Ring_Alloc * ring, size_t size) {
    if (ring->occupied + size >= ring->capacity) {
        ring->occupied = 0;
    } 
    uint8_t * address = &ring->memory[ring->occupied];
    ring->occupied += size;
    return address;
}

void ring_clear(Ring_Alloc * ring) {
    mem_set(ring->memory, 0, ring->capacity);
    ring->occupied = 0;
}

void ring_free(Ring_Alloc * ring) {
    free(ring->memory);
}

int main(void) {

    Arena_Alloc arena = {};
    Pool_Alloc  pool = {};
    
    set_allocator(arena);
    int * ptr = alloc(sizeof(int));
    
    set_allocator(pool);
    float * ptr = alloc()
    
    return 0;
}
