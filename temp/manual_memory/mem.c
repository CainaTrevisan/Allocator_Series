/*
MANUAL MEMORY MANAGEMENT
1) Why is it important?
 - control
 - fast
 - not that hard
 - choose what's best for each use case
 - from a language perspective not having manual memory management limits the programmers.
 - by learning you understand computers better and become a better programmer
 - it makes you write code thinking about pools of objects which is generally what makes code fast and simple anyway.

2) What we'll learn?
 - stack vs heap
 - cache
 - different techniques for manual memory management from simpler to complicated
 - brief overview on how to do it in different languages

3) Allocators:
  arena
  stack
  pool
  ring buffer


Strategies:
1) Never free. Let the OS handle it.
2) Allocate everything on the stack. arrays[LENGTH] and custom malloc with a back buffer.
3) 
*/

/*
Our First custom allocator:

We'll implement our first custom allocator.
It's gonna very easy and naive but also surprisingly useful.  
All that we're going to do is reserve some memory on the stack and return adresses within that memory region.
*/

#include <stdio.h>  // fprintf
#include <stdlib.h> // exit

//First we allocate the memory:
#define CAPACITY 1 << 10 // KB
char memory[CAPACITY];

// We're also gonna have to keep track of how much of that memory is in use.
// At the beginning it's gonna be zero because all of the memory is available.
unsigned in_use = 0;

// Next we need a function to allocate memory.
// It receives how many bytes it needs to allocate as an argument
// and returns a memory address for a region that contains valid memory for use later.
// The caller might use this memory for different types so we need to use void * to allow him to do that.

// This is the signature for the function. Notice how it's exactly the same as malloc.
void * alloc(unsigned size);

// This is all that we need to do to provide the memory address:
// 1) return an address for a region with sufficient memory
// 2) update how much memory is in use

// Notice that we get the address `&memory[in_use]` before updating `in_use`
// because we need to return the address from the start.  
void * alloc_v1(unsigned size) {
  char * address = &memory[in_use];
  in_use += size;
  return address;
}

// Drawing of linear allocated memory*

// This implementation has some problems but it has the core idea for pretty much all of the fast allocators out there.
// It's really small and it performs no expensive operations. 

// The main problem is that the return address could be out of bounds if we allocate more than `CAPACITY`.
// So let's add a check for that case.
void * alloc(unsigned size) {
  unsigned new_in_use = size + in_use;
  if (new_in_use >= CAPACITY) {
    fprintf(stderr, "[ERROR] Out of Memory. Capacity: %u, Tried to use %u\n", CAPACITY, new_in_use);
    exit(0);
  } 
  
  char * address = &memory[in_use];
  in_use = new_in_use;
  return address;
}

// In this case we decided to simply output and error and then crash.
// While in development if we run into this problem all that we'd need to do is provide a bigger CAPACITY to fix the problem.

// Rather than crashing directly from the allocator it's perhaps better to return `NULL`
// and let the caller check the pointer and decide how to handle. 

// The stack memory is limited. If we actually need a lot of memory we'd have to allocate from the heap.
// It's very easy to apply the same idea but use heap memory instead

// All that we need to do is allocate memory from the heap with malloc on the first time the function is called.
// And we know that only happens when `in_use` is still 0. 

char *memory_v3 = NULL;
void * alloc_v3(unsigned size) {
  
  if (in_use == 0) {
    memory_v3 = malloc(CAPACITY);
  }
  
  unsigned new_in_use = size + in_use;
  if (new_in_use >= CAPACITY) {
    fprintf(stderr, "[ERROR] Out of Memory. Capacity: %u, Tried to use %u\n", CAPACITY, new_in_use);
    exit(0);
  } 
  
  char * address = &memory_v3[in_use];
  in_use = new_in_use;
  return address;
}

// This version might look strictly better than the other one but actually there is a tradeoff.
// malloc is an expensive operation but that's not important since in this case it's only gonna be called once.
// But the memory from the heap is generally speaking slower than what we get from the stack.
// The stack is memory the OS allocated alongside the proccess that our program is gonna launch.
// It's gonna be nearby so it's very fast.

// Since now we're allocating from the heap we need to think about freeing the memory.
// First of all, the OS automatically deallocated any memory our program used when it's terminated.
// So, actually, the first question is whether we care about deallocating.
// It's gonna be done by the OS anyway. If we can it's simpler and faster to just not do it.

// Beginners are usually taught to always cleanup and that's good for learning but in this series we're trying to be more thorough.

// The answer comes down to lifetime. How long do we expect our program to run?
// Is it the kind of thing that we fire and does some work fast or is it something that keeps running for a long time?
// A server is obviusly the latter. A browser or text editor also.
// But something like a json parser? a compiler? any program that runs in seconds or very few minutes is probably ok not worrying about freeing memory.

// But let's say that we reaaly need to free. How we'd do it for the allocator above?
// It's simple. there was only one call to malloc so we actually just need to call free once.

void free() {
  free(memory_v3);
}

// We could have allocated memory for millions of objects but freeing them is that simple.
// Also obviously very fast.

// There's another operation that can be really useful and is also very simple to implement usually called reset or clear.
// All we do is se the occupied variable to 0. Then the next calls to alloc are gonna reuse the memory from before.
// We can simply overwrite the memory. It's kind of a free and alloc together that can be used in certain cased but very cheap.

void reset() {
  in_use = 0;
}
// Any data that you had before we'll be corrupted so this should be treated like a free.
// Just like accessing the contents of region that was already freed can give you garbage data.   

// I'd recommend zero initializing the memory to avoid bugs.
// Generally speaking, zero initializing is very good.
// And if you always do it you can write code that expects this behavior.
// This tends to lead to simpler code.

void reset_v2() {
  for (size_t i = 0; i < in_use; i += 1) {
    memory[i] = 0;
  }
  in_use = 0;
}

// Seeing how simple and fast these alloc and free are really starts to put into perspective how
// managing memory is actually not that hard. And since that's the case maybe the price we pay
// for complex mechanisms like garbage collectors and reference counting is not worth it.

// This is just the simplest allocator. Things are gonna get more complicated but actually not that much.


// ARENA

// Now let's get into Arena allocators. Arenas are basically the same thing we've done before.
// But we're gonna pack the global variables into a struct and that we'll get us some versatility.

typedef struct {
  char * memory;
  unsigned occupied;
} Arena;

void * arena_alloc(Arena arena[static 1], size_t size) {
  if (arena->occupied == 0) {
    arena->memory = calloc(1, CAPACITY);
  }
  
  size_t new_occupied = arena->occupied + size;
  if (new_occupied >= CAPACITY) {
    fprintf(stderr, "[ERROR] Out of Memory. Capacity: %u, Tried to use %u\n", CAPACITY, new_occupied);
    exit(0);
  }
  
  char * address = &arena->memory[arena->occupied];
  arena->occupied = new_occupied;
  return address;
}

void arena_reset(Arena arena[static 1]) {
  for (size_t i = 0; i < arena->occupied; i+=1) arena->memory[i] = 0;
  arena->occupied = 0;
}

void arena_free(Arena arena) {
  free(arena.memory);
}

// As you can see, not much changed.
// When we alloc and free we have to pass the arena but that's a very small inconvenience.

// The first advantage is that we're not using global variables. In this case I think it makes the code less obscure.

// The main thing is that we can have several Arenas.
// We can keep one just for the strings in the program.
// Another for temporary data and regularly reset the Arena.
// Maybe also one for the things that have a really long lifetime in our program?

// All this examples show the different ways that we can use the same concept from before now.

// There infinite options and we can arrange the data and memory in our program much better.
// This can help communicate the usage or lifetimes of different data in a program.
// It helps understandability of the system.

// It's even possible to compose Arenas inside other Arena.

   

int main(void) {
  return 0;
}
