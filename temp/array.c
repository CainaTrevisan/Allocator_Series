#include <stdio.h>

typedef struct {
	const int * data;
	size_t len;
} IntArray;

#define array_at(arr, i) \
	(i < 0 || i >= arr.len) ? \
		fprintf(stderr, "ERROR: Attempt to index outside valid array index range."\
						        "Index: %zu, Length: %zu\n", i, arr.len) : \
		arr.data[i]

int main(void) {

	IntArray arr = {.len};
	
	return 0;
}
