/* 
 * alloc_or_error allocates memory or emits an error message and exit if the allocation failed.  
 *
 * The allocated memory is zero initialized by default.
 * To have it be unitialized and gain some performance call it like this:
 *   alloc_or_error(size, .unitialized = true);
 */

#ifdef _WIN32
#include <windows.h> // HeapAlloc, HeapFree, HeapReAlloc, perror, size_t

#else
#include <sys/mman.h>   // mmap
#include <linux/mman.h> // MAP_UNINITIALIZED
#include <stdlib.h>     // malloc, calloc, realloc, free, exit
#include <stdio.h>      // perror
#include <errno.h>      // errno
#endif

typedef struct {
  bool   uninitialized;
} Alloc_Options;

#define alloc_or_error(size, ...) alloc_or_error_impl(size, (Alloc_Options){ __VA_ARGS__ } )

void * alloc_or_error_impl(size_t size, Alloc_Options options) {
    
#ifdef _WIN32
  int flag = (options.unitialized) ? 0 : HEAP_ZERO_MEMORY;  
  void * res = HeapAlloc(GetProcessHeap(), flag, size);
  if (res == nullptr) {
    perror("[ERROR]");
    exit(errno);
  }

#else
  int uninitialized = (options.uninitialized) ? MAP_UNINITIALIZED : 0;
  void * res = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE | uninitialized , -1, 0);
  if (res == MAP_FAILED) { 
    perror("[ERROR]");
    exit(errno);
  }

#endif // Platform Alloc

  return res;
}

void * realloc_or_error(void * ptr, size_t size) {
#ifdef _WIN32 
  void * new_ptr = HeapReAlloc(GetProcessHeap(), 0, ptr, size);
  if (new_ptr == nullptr) {
    perror("[ERROR]");
    exit(errno);
  }

#else    
  void * new_ptr = mmap(ptr, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE , -1, 0);
  if (new_ptr == MAP_FAILED) {
    perror("[ERROR]");
    exit(errno);
  }

#endif // Platform Realloc

  return new_ptr;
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

int main(void) {
  char ** str = alloc_or_error(1<<12, .uninitialized = false);
  *str = "Hello";
  printf("%s", *str);
  str = realloc_or_error(str, 1<<14);
  *str = "Hello";
  delete(str);

  return 0;
}

// @Incomplete: exit with error code on windows
// Use my error()
