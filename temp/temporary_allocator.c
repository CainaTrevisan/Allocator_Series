#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <linux/mman.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>

/* Utilities -------------------------------------------------------------------- */
#define warn(...) do {                                                          \
    fprintf(stderr, "%s: %d: %s()\n[WARNING] ", __FILE__, __LINE__, __func__);  \
    fprintf(stderr, __VA_ARGS__);                                               \
    fprintf(stderr, "\n\n");                                                    \
} while(0)

#define error(exit_code, ...) do {                                           \
    fprintf(stderr, "%s: %d: %s()\n[ERROR] ", __FILE__, __LINE__, __func__); \
    if (errno) perror("");                                                   \
    fprintf(stderr, __VA_ARGS__);                                            \
    if (!exit_code) {                                                        \
        exit((errno) ? errno : 1);                                           \
    }                                                                        \
    exit(exit_code);                                                         \
} while(0);

void * alloc_or_error(size_t size) {
    
#ifdef _WIN32
  void * res = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size);
  if (res == nullptr) error(0, "");

#else
  void * res = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE | MAP_UNINITIALIZED , -1, 0);
  if (res == MAP_FAILED) error(0, "");

#endif // Platform Alloc

  return res;
}

void delete(void * ptr) {
#ifdef _WIN32
  HeapFree(GetProcessHeap(), 0, ptr);
#else
  int err = munmap(ptr, 1);
  if (err) {
    perror("[ERROR]");
    exit(errno);
  }
#endif 
}
/* ----------------------------------------------------------------------------- */

size_t TEMPORARY_ALLOCATOR_DEFAULT_CAPACITY = 1 << 15; // 32KB

typedef struct {
    uint8_t * data;
    size_t    occupied; 
    size_t    capacity;
    bool      is_using_buffer;
} Temporary_Allocator;

typedef struct {
    uint8_t * buffer;
    size_t    capacity;
} Temp_Options;

#define make_temp(...) make_temp_impl( (Temp_Options){__VA_ARGS__} ) 

Temporary_Allocator make_temp_impl(Temp_Options options) {

    Temporary_Allocator temp = {};

    if (options.buffer != nullptr) {
        if (options.capacity == 0) {
            error(0, "When providing a buffer, capacity must also be provided and should not be zero.");
        }
        temp.capacity        = options.capacity;
        temp.data            = options.buffer;
        temp.is_using_buffer = true;

    } else {
        temp.capacity = TEMPORARY_ALLOCATOR_DEFAULT_CAPACITY;
        temp.data     = alloc_or_error(temp.capacity); 
    }

    return temp;
}

void * temp_alloc(Temporary_Allocator temp[static 1], size_t size) {

    if (temp->occupied >= temp->capacity) {
        error(0, "Temporary Allocator capacity was reached.");
    }

    size_t old_occupied = temp->occupied;
    temp->occupied += size;
    
    return &temp->data[old_occupied];
}


void temp_clear(Temporary_Allocator temp[static 1]) {
    temp->occupied = 0;
    memset(temp->data, 0, temp->capacity); // @ZeroInitialize
}

void temp_free(Temporary_Allocator temp) {
    if (temp.is_using_buffer) {
        warn("Illegal free attempt. When a buffer is provided it's the caller's responsibility to free it.");
        return; 
    } 
    delete(temp.data);
}

void test (void) {
    Temporary_Allocator temp = make_temp();   
    printf("%zu %zu\n", temp.capacity, temp.occupied);
    int * i = temp_alloc(&temp, sizeof(*i));
    *i = 5;
    printf("%d\n", *i);
    temp_clear(&temp);
    printf("%d\n", *i);
    temp_free(temp);
}

// Uncomment to test
int main(void) { test(); return 0; }

// TODO: find a better name for Temporary Allocator
