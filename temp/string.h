#ifndef STRING_H
#define STRING_H

#include <stdint.h>
#include <stdio.h>

typedef struct {
	const char * data;
	size_t len;
} String_View;

typedef struct {
	const char * data;
	size_t len;
	size_t cap;
} String_Builder;

#ifdef STRING_IMPLEMENTATION

size_t cstr_len(const char cstr[static 1]) {
	size_t len = 0;
	while(cstr[len]) {
		len += 1;
	}
	return len;
}

String_View sv(const char cstr[static 1]) {
	return (String_View) {
		.data = cstr,
		.len  = cstr_len(cstr),
	};
}

void sv_print(String_View sv) {
	fwrite(sv.data, sv.len, 1, stdout);
}

// Slice is non inclusive; end index is not included in the resulting slice
String_View sv_slice(String_View sv, size_t begin, size_t end) {
	return (String_View) {
		.data = &sv.data[begin],
		.len  = end - begin,
	};
}

String_View read_file(const char filepath[static 1]) {
	(void) filepath;
	return (String_View){0};
}

void sb_append(String_Builder builder[static 1]) {
	(void) builder;
}

#endif // STRING_IMPLEMENTATION
#endif // STRING_H
