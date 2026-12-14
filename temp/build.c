#define BUILD_IMPLEMENTATION
#include "build.h"

#define DYNAMIC_ARRAY_IMPLEMENTATION
#include "dynamic_array.h"

int main(void) {
	
	Command cmd = {0};
	
	da_append_many(&cmd, ((String_View[]) { 
		sv("clang"),
		sv("test.c"),
		sv("-o"),
		sv("test"),
		// sv("-Wall"),
		// sv("-Wextra"),
		sv("-fuse-ld=lld"),
		sv("-g"),
		sv("-gcodeview"),
		sv("--for-linker"),
		sv("--pdb=test.pdb"),
}));

	command_run(cmd);

	da_clear(&cmd);	
	da_append(&cmd, sv("test"));
	command_run(cmd);
}
