#ifndef ALLOC_H
#define ALLOC_H

#include <stdbool.h>
#include <windows.h>

#ifndef DYNAMIC_ARRAY_RESERVE_SIZE
#define DYNAMIC_ARRAY_RESERVE_SIZE (1024ULL * 1024ULL * 1024ULL) // 1GB
#endif 

#define LOG_IMPLEMENTATION
#include "log.h"

#ifdef ALLOC_IMPLEMENTATION

// @ROBUSTNESS: If dest and source memory regions overlap it leads to undesired behavior 
static void mem_copy(const void * dest, const void * source, size_t size) {
  uint8_t * d = (uint8_t *) dest;
  uint8_t * s = (uint8_t *) source;
  
  for (size_t i = 0; i < size; i += 1) {
    d[i] = s[i];
  }
}

static void mem_set(const void * mem, uint64_t value, size_t size) {
  uint8_t * m = (uint8_t *) mem;
  for (size_t i = 0; i < size; i += 1) {
    m[i] = value;
  }
}

static void * mem_reserve(size_t size) {
  uint8_t * address = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_NOACCESS); 
  if (address == NULL) { 
    panic("Failed to reserve memory.");
  }
  return address;
}

static void mem_commit(void * memory, size_t size) {
  if (size > DYNAMIC_ARRAY_RESERVE_SIZE) {
    panic("Reached reserved memory capacity. "
          "Reserved: %zu, Commited: %zu",
          DYNAMIC_ARRAY_RESERVE_SIZE,
          size
    );
  }

  void ** mem = (void **) memory; 
  if (!mem) {
    panic("Attempt to dereference null pointer 0x%p.\n", memory);
  }
  
  *mem = VirtualAlloc(*mem, size, MEM_COMMIT, PAGE_READWRITE); 
  if (!*mem) {
    panic("Failed to commit memory.");
  }
}

static void * mem_reserve_commit(size_t size) {
  uint8_t * memory = mem_reserve(size);
  mem_commit(&memory, size);
  return memory;
}

static void mem_free(void * memory) {
  bool ok = VirtualFree(memory, 0, MEM_RELEASE); 
  if (!ok) { 
    panic("Failed to free memory.");
  }
}

#endif // ALLOC_IMPLEMENTATION
#endif // ALLOC_H
