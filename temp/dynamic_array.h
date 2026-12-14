#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <stdint.h>
#include <stdbool.h>

#define LOG_IMPLEMENTATION
#include "log.h"

#define ALLOC_IMPLEMENTATION
#include "alloc.h"

#ifndef DYNAMIC_ARRAY_RESERVE_SIZE
#define DYNAMIC_ARRAY_RESERVE_SIZE (1024ULL * 1024ULL * 1024ULL) // 1GB
#endif 

#ifdef DYNAMIC_ARRAY_IMPLEMENTATION

#define da_append(array, elem)                                                     \
do {                                                                               \
  if (!(array)->data) {                                                            \
    (array)->cap  = ((array)->cap) ? (array)->cap : 32 * sizeof((array)->data[0]); \
    (array)->data = mem_reserve(DYNAMIC_ARRAY_RESERVE_SIZE);                       \
    mem_commit(&(array)->data, (array)->cap);                                      \
  }                                                                                \
  if ((array)->len * sizeof((array)->data[0]) >= (array)->cap) {                   \
    (array)->cap *= 2;                                                             \
    mem_commit(&(array)->data, (array)->cap);                                      \
  }                                                                                \
  (array)->data[(array)->len] = (elem);                                            \
  (array)->len += 1;                                                               \
} while(0)

#define ARRAY_SIZE(arr) ( sizeof((arr)) / sizeof((arr)[0]) )

#define da_append_many(array, elems)                     \
do {                                                     \
  for (size_t i = 0; i < ARRAY_SIZE((elems)); i += 1) {  \
    da_append((array), (elems)[i]);                      \
  }                                                      \
} while(0)

#define da_unordered_remove(arr, index)                                        \
do {                                                                           \
  if ((index) < 0 || (index) >= (arr)->len) panic("Index is out of bounds.");  \
  (arr)->len -= 1;                                                             \
  (arr)->data[(index)] = (arr)->data[(arr)->len];                              \
} while(0)

#define da_clear(arr)                   \
do {                                    \
  mem_set((arr)->data, 0, (arr)->len);  \
  (arr)->len = 0;                       \
} while(0)

#define da_free(arr) ( mem_free((arr)), (arr)->len = 0, (arr)->cap = 0 )

#endif // DYNAMIC_ARRAY_IMPLEMENTATION
#endif // DYNAMIC_ARRAY_H
