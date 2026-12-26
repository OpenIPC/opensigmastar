/* Forced into every file of the release build. The stock libraries import
 * uClibc's __assert, which musl's headers do not declare. */
extern void __assert(const char *assertion, const char *file, int line,
		     const char *function) __attribute__((noreturn));
