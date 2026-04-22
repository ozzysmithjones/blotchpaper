#include <cstdio>
#include <cstdarg>
#include "standard.hpp"

void bug(const char* message, ...) {
   // Simple way to get a breakpoint in debug build. 
   // TODO: When C++ 26 arrives, maybe update this to std::breakpoint_if_debugging from the <debugging> header.
   assert(false);


   // TODO: Also log to a file
   va_list list;
   va_start(list, message);
   vfprintf(stderr, message, list);
   va_end(list);
}
