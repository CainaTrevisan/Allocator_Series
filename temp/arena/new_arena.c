#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

/*
@Refactor:   allor_or_error into its own header
@Incomplete: implement realloc_or_error and free_or_error
*/

/* 
@Document: make, init, alloc, destroy, reset, clear, free teminology
*/

typedef struct {
  size_t nmemb;
  bool   unitialized;
} Alloc_Options;

#define alloc_or_error(size, ...) alloc_or_error_impl( size, (Alloc_Options){ .nmemb = 1, __VA_ARGS__ } )

void * alloc_or_error_impl(size_t size, Alloc_Options options) {
  void * res = (options.unitialized) ? malloc(size):
                                       calloc(options.nmemb, size);
  if (res == NULL) { 
    fprintf(stderr, "[ERROR] ");
    perror("");
    exit(errno);
  }
  return res;
}

// @Incomplete: support varargs 
void error(const char * message) {
  if (message) {
    fprintf(stderr, message);
  }
  exit(1);
}

typedef struct {
  uint8_t ** pages;
  size_t     pages_length;
  size_t     occupied;
} Arena;

enum {ARENA_PAGE_SIZE = 1 << 13}; // 4K

Arena make_arena() {
  Arena arena = {
    .pages_length = 1,
    .occupied     = 0,
  };
  
  arena.pages    = alloc_or_error(arena.pages_length);
  arena.pages[0] = alloc_or_error(ARENA_PAGE_SIZE); 
  
  return arena;
}
// @Incomplete: handle the case when new allocation + occupied is bigger than page size 
void * arena_alloc(Arena arena[static 1], size_t size) {
  if (size > ARENA_PAGE_SIZE) {
    error("Can't allocate a region that is bigger than ARENA_PAGE_SIZE");  
  }
  
  size_t new_size = arena->occupied + size;
  size_t old_size = arena->occupied;
  size_t capacity = arena->pages_length * ARENA_PAGE_SIZE;
  if (new_size >= capacity) {
    arena->pages[arena->pages_length] = alloc_or_error(ARENA_PAGE_SIZE);
    arena->pages_length += 1;
    arena->pages = realloc(arena->pages, arena->pages_length * ARENA_PAGE_SIZE);
  }
  arena->occupied = new_size;
  return &arena->pages[arena->pages_length - 1][old_size];
}

typedef struct { bool do_not_zero; } Clear_Options;

#define arena_clear(arena, ...) arena_clear_impl(arena, (Clear_Options){ __VA_ARGS__ } )

void arena_clear_impl(Arena arena[static 1], Clear_Options options) {
  arena->occupied = 0;
  if (!options.do_not_zero) {
    for (size_t i = 0; i < arena->pages_length; ++i) {
      memset(arena->pages[i], 0, ARENA_PAGE_SIZE);
    }
  }
  arena->pages_length = 1;
}

void arena_free(Arena arena) {
  for (size_t i = 0; i < arena.pages_length; ++i) {
    free(arena.pages[i]);
  }
}

int main(void) {
  Arena arena = make_arena();
  int * a = arena_alloc(&arena, sizeof(*a));
  *a = 5;
  printf("%d\n", *a);
  int * b = (int *)arena.pages[0];
  printf("%d\n", b[0]);

  char ** str = arena_alloc(&arena, sizeof(char[1 << 13]));
  *str = "Hello";
  printf("%s\n", *str);
  char * c = (char *)arena.pages[0];
  printf("%s\n", *arena.pages[0]);

  arena_clear(&arena);
  printf("%d\n", *a);
  printf("%d\n", arena.pages[0][0]);
  arena_free(arena);
  return 0;
}
