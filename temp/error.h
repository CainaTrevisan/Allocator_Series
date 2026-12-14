#include <stdio.h>  // vfprintf fprintf
#include <stdlib.h> // malloc exit
#include <stdarg.h> // va_list va_start va_end
#include <errno.h>  // errno

// Uncomment to test.
//#define DEBUG

void debug(const char format[static 1], ...) {
#ifdef DEBUG
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
#endif // DEBUG
}

#define warn(...) do {                                                          \
    fprintf(stderr, "%s: %d: %s()\n[WARNING] ", __FILE__, __LINE__, __func__);  \
    fprintf(stderr, __VA_ARGS__);                                               \
    fprintf(stderr, "\n\n");                                                    \
} while(0)

#define error(exit_code, ...) do {                                           \
    fprintf(stderr, "%s: %d: %s()\n[ERROR] ", __FILE__, __LINE__, __func__); \
    if (errno) perror("");                                                   \
    fprintf(stderr, __VA_ARGS__);                                            \
    if (!exit_code) {                                                        \
        exit((errno) ? errno : 1);                                           \
    }                                                                        \
    exit(exit_code);                                                         \
} while(0);

void tests(void) {
    /* debug() prints to stderr if DEBUG has been defined.
       This can be done with #define DEBUG before the declaration of debug().
       Or by compiling with the flag -DDEBUG.
    */
    debug("Starting\n");
    debug("At %s in line %d\n\n", __func__, __LINE__);
    
    /* warn() prints a warning. */
    warn("");
    warn("operation invalid");
    warn("Expected: %d. Got: %d", 0, 1);

    /* error() prints an error and exits with the provided exit code.
       If the exit code is zero then errno is used instead and perror() is invoked.
       If errno is not set then 1 is used. 
    */

    // Forces malloc to error to test errno and perror().
    // Comment to see the different behavior.
    malloc((long unsigned)~0);

    // Uncomment to test    
    //error(0, "");
    //error(15, "Invalid operation. Exiting.");
    error(0, "Expected: %d. Got: %d", 0, 1);
}

//int main() { tests(); return 0; }
