#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    ALLOCATE,
    REALLOCATE,
    RESET,
    DEALLOCATE
} Allocator_Mode;

 typedef void *(allocator)(Allocator_Mode mode, size_t size, void * data) Allocator;

typedef struct AllocatorInfo {
    Allocator allocator;
    AllocatorMode mode;
    size_t size;
    void * data;
} AllocatorInfo;

// DEFAULT ALLOCATOR
void * default_allocator(Allocator_Mode mode, size_t size, void * data) {
    switch (mode) {
    case ALLOCATE:
        return malloc(size);
    case REALLOCATE:
        return realloc(data, size);
    case DEALLOCATE:
        free(data);
        return NULL;
    case RESET:
        return memset(data, 0, size);
    }
}

// WRAPPERS
void * allocate_impl(AllocatorInfo info) {
    if (!info.allocator) {
        return default_allocator(ALLOCATE, info.size, NULL);
    }
    return allocator(ALLOCATE, info.size, NULL);
}

void * realloc(AllocatorInfo info) {
    return allocator(REALLOCATE, data, size);
}

void * dealloc(AllocatorInfo info) {
    return allocator(DEALLOCATE, data);
}

int main(void) {
    int * n = allocate(sizeof(n));
    *n = 5;
    printf("%d\n", *n);
}
