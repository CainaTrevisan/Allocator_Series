/* 
 * alloc_or_error allocates memory or emits an error message and exit if the allocation failed.  
 *
 * The allocated memory is zero initialized by default.
 * To have it be unitialized and gain some performance call it like this:
 *   alloc_or_error(size, .unitialized = true);
 */

#include <stdlib.h>  // malloc, calloc, realloc, free, exit
#include <stdio.h>   // perror
#include <errno.h>   // errno
#include <assert.h>  // assert
#include <stdbool.h> // bool

/* UTILITIES ---------------------------------------------------------------- */

#define error(exit_code, ...) do {                                           \
    fprintf(stderr, "%s: %d: %s()\n[ERROR] ", __FILE__, __LINE__, __func__); \
    if (errno) perror("");                                                   \
    fprintf(stderr, __VA_ARGS__);                                            \
    if (!exit_code) {                                                        \
        exit((errno) ? errno : 1);                                           \
    }                                                                        \
    exit(exit_code);                                                         \
} while (0)

// Just to test. Could be removed. 
static bool str_equal(const char s1[static 1], const char s2[static 1]) {
    for (size_t i = 0; s1[i] && s2[1]; ++i) {
        if (s1[i] != s2[i]) return false;
    }
    return true;
}
/* -------------------------------------------------------------------------- */

typedef struct {
  bool   unitialized;
} Alloc_Options;

#define alloc_or_error(size, ...) alloc_or_error_impl(size, (Alloc_Options){ __VA_ARGS__ } )

void * alloc_or_error_impl(size_t size, Alloc_Options options) {
  void * res = (options.unitialized) ? malloc(size) :
                                       calloc(1, size);
  if (!res) error(0, "");
  return res;
}

void * realloc_or_error(void * ptr, size_t size) {
  void * new_ptr = realloc(ptr, size);
  if (!new_ptr) error(0, "");
  return new_ptr;
}

static int tests(void) {
  {
    int * n = alloc_or_error(sizeof(*n));
    assert(*n == 0);
    *n = -7;
    assert(*n == -7);
    free(n);   
  }
  {
    char **str = alloc_or_error(sizeof(char[5]), .unitialized = false);
    *str = "Hello";
    assert(str_equal(*str, "Hello")); 

    str = realloc_or_error(str, sizeof(char[11]));
    *str = "HELLO WORLD";
    assert(str_equal(*str, "HELLO WORLD")); 

    free(str);
  }
  {
    int *n = alloc_or_error((long unsigned)~0);
    assert(*n); 
  }
  return 0;
}

// Uncomment to test
int main() { tests(); return 0; }

/* TODO: Investigate warnings */
