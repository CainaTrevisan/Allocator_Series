#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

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

typedef struct Temporary_Storage_Info {
    size_t occupied;
    size_t capacity;
} Temporary_Storage_Info;

void * temporary_allocator(Allocator_Mode mode, size_t size, void * data) {
    Temporary_Storage_Info * info = __context->allocator_data;
    switch(mode) {
    case ALLOCATE: { 
        if (info->occupied >= info->capacity) {
            puts("Error: Temporary Storage capacity exceeded.");
            exit(0);
        }
        uint8_t * data = __context->data;
        uint8_t * address = &data[info->occupied];  
        info->occupied += size;
        return address;
    }
    case RESET:
        info->occupied = 0;
        return NULL;
    default:
        puts("Mode not supported");
        return NULL;
    }
}

#define temporary_storage(size)                                         \
    uint8_t macrovar(__storage__)[(size)] = {0};                        \
    Temporary_Storage_Info macrovar(__info__) = { .capacity = (size)};  \
    Context macrovar(__ctx__) = {                                       \
        .allocator      = temporary_allocator,                          \
        .allocator_data = &macrovar(__info__),                          \
        .data           = macrovar(__storage__ )                        \
    };                                                                  \
    new_context(macrovar(__ctx__))\

void * stupid_leaky_allocator(Allocator_Mode mode, size_t size, void * data) {
    switch(mode){
    case ALLOCATE:
        return malloc(size*2);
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
    Context ctx = { .allocator = stupid_leaky_allocator };
    new_context(ctx) {
        test();

        temporary_storage(200) {
            test();
        }
    }
    test();
}
