#ifndef BUILD_H
#define BUILD_H

#include <stdint.h>
#include <stdlib.h>
#include <process.h>

#define STRING_IMPLEMENTATION
#include "string.h"

#define RING_ALLOC_IMPLEMENTATION
#include "ring_alloc.h"

typedef struct {
	String_View * data;
	size_t len;
	size_t cap;
} Command;

// TODO
typedef struct {
	String_View compiler;
	String_View flags;
	String_View defines;
	String_View executable;
	String_View entrypoint;
} Build_Options;

#ifdef BUILD_IMPLEMENTATION

void compile() {
}

// TODO: accept receiving a custom allocator 
void command_run(Command command) {
	Ring_Alloc ring = {0};
	const char ** args = ring_alloc(&ring, sizeof(char *[command.len]));
	
	for (size_t i = 0; i < command.len; i += 1) {
		args[i] = command.data[i].data;
	}
	
	_spawnvp(_P_WAIT, args[0], args);
	ring_free(&ring);
}

void compile_and_run() { }


#endif // BUILD_IMPLEMENTATION
#endif // BUILD_H
