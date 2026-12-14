#ifndef LOG_H
#define LOG_H

#include <windows.h>
#include <stdarg.h>
#include <stdio.h>

/*
FUTURE IMPLEMENTATION IDEAS
  log:   message that is always printed.
  debug: message that is printed if DEBUG is defined.
  warn:  message that indicates an undesired behavior that could lead to bugs.
  error: message that indicates an error. An error code is returned and registered in a global error manager.
  panic: message that indicates a severe error. Immediately aborts and returns error code.
*/

#ifdef LOG_IMPLEMENTATION 

#define panic(message, ...) (panic_impl(__FILE__, __LINE__, (message), #__VA_ARGS__))

static void panic_impl(const char file[static 1], int line, const char message[static 1], ...) {
  int error = GetLastError();
  va_list(args);
  va_start(args, message);
  fprintf(stderr, "%s:%d [PANIC %d] ", file, line, error);
  vfprintf(stderr, message, args);
  exit(error);   
}

#endif // LOG_IMPLEMENTAION

#endif // LOG_H
