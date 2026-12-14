#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

// Allocator Declarations 
typedef enum {
    ALLOCATE,
    REALLOCATE,
    RESET,
    DEALLOCATE
} Allocator_Mode;

typedef void * (*Allocator)(Allocator_Mode mode, size_t size, void * data);

// Context Stuff 
typedef struct Context {
    Allocator allocator;
    void * allocator_data;
    void * data;
} Context; 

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

enum { NESTED_CONTEXTS_LIMIT = 20 };
Context __context_stack[20];
Context * __context = __context_stack;

void context_init() {
    __context_stack[0].allocator = &default_allocator; 
}

void context_push(Context ctx) {
    assert(__context - __context_stack <= 20 /* Error: Nested Contexts limit exceeded*/);
    __context++; 
    *__context = ctx;
}

void context_pop() {
    assert(__context >= __context_stack /* Error: Extra pop_context. */);
    __context--; 
}

#define concat1(a, b) a ## b
#define concat(a, b) concat1(a,b)
#define macrovar(name) (name##__LINE__)

#define block(start, end) for (             \
    uint8_t macrovar(__i__) = (start, 0);   \
    !macrovar(__i__);                       \
    macrovar(__i__) += (end, 1))

#define new_context(ctx) block(context_push((ctx)), context_pop()) 

// Memory allocation functions
void * allocate(size_t size) { 
    return __context->allocator(ALLOCATE, size, NULL);
}

void * reallocate(size_t size, void * data) {
    return __context->allocator(REALLOCATE, size, data);
}

void deallocate(void * data) {
    __context->allocator(DEALLOCATE, 0, data);
}

void * reset(size_t size, void * data) {
    return __context->allocator(RESET, size, data);
} 

// Custom allocator implemementation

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
    context_init();
    test();
    Context ctx = { 
        .allocator = pool_allocator,
        .allocator_data = &(Pool_Info) { .elem_size = sizeof(int) }
    };
    new_context(ctx) {
        test();
    }
    test();
}
