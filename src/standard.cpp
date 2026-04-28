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

static void destroy_arena_memory_blocks(block* block) {
   block* to_free = m_first;
   while (to_free) {
      block* next_to_free = to_free->next;
      std::free(to_free);
      to_free = next_to_free;
   }
}

arena::arena() : m_first(nullptr), m_last(nullptr), m_bump_pointer(0) {
}

arena::arena(arena&& other) noexcept {
   m_first = other.m_first;
   m_last = other.m_last;
   m_bump_pointer = other.m_bump_pointer;
   other.m_bump_pointer = 0;
   other.m_last = nullptr;
   other.m_first = nullptr;
}

arena& arena::operator=(arena&& other) noexcept {
   return *this;
}

arena::~arena() {
};
