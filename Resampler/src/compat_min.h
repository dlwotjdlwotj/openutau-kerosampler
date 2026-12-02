/* libpyin expects the MSVC min() macro on Windows; MinGW does not provide it. */
#if defined(_WIN32) && !defined(min)
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif
