#pragma once
#include <cstddef>
#include <cstdint>
#include <cassert>
#include <cstring>
#include <iterator>
#include <type_traits>
#include <concepts>

/* 
This file contains standard, generic data-structures that could be used throughout any file. Put this in a precompiled-header to reduce compile times.
 */

// using std::ptrdiff_t instead of size_t for indexing (signed).
// The extra range with unsigned is almost unnecessary and signed arithmetic can be less bug-prone sometimes (reverse for-loop is easier).
using int_index = std::ptrdiff_t;

// Static cast is verbose :P
template<typename To, typename From>
[[nodiscard]] constexpr To as(From value) {
   return static_cast<To>(std::forward<From>(value));
}

template<typename T>
class slice;

template<typename T>
class maybe;

template<typename T, int_index N>
class static_array;

template<typename T, int_index N>
class capped_array;

template<typename T, int_index N>
class bounded_index_iterator;

template<typename T, int_index N>
class bounded_index_range;

// Deliberately using C-style strings and var-args to avoid exploding compilation times...
// I could do this with std::prinln style templates but then a _lot_ of code gets generated for something very simple.
// We just assume that this will only be used with string-literals and forwarded to internal C functions anyway.
void bug(const char* message, ...);

template<typename T, int_index N>
class bounded_index {
   public:
      [[nodiscard]] constexpr int_index get() const {
         return m_index;
      }

      template<int_index I>
         constexpr void set() {
            static_assert(I < N, "Cannot set a bounded index to an index that is out of bounds at compile time.");
            m_index = I;
         }

      template<int_index I>
      [[nodiscard]] static consteval bounded_index<T, N> create() {
         static_assert(I < N, "Cannot create a bounded index with an index that is out of bounds at compile time.");
         bounded_index<T, N> index;
         index.m_index = I;
         return index;
      }

   private:
      constexpr bounded_index(int_index i) : m_index(i) {}
      int_index m_index = 0;

      friend class static_array<T, N>;
      friend class capped_array<T, N>;
      friend class bounded_index_iterator<T, N>;
};

template<typename T, int_index N>
class bounded_index_iterator {
   public:
      [[nodiscard]] constexpr bounded_index<T, N> operator*() {
         assert(m_index < N);
         return bounded_index<T, N>(m_index);
      }

      constexpr bounded_index_iterator& operator++() {
         ++m_index;
         return *this;
      }

      [[nodiscard]] constexpr bool operator==(const bounded_index_iterator& other) const {
         return m_index == other.m_index;
      }

      [[nodiscard]] constexpr bool operator!=(const bounded_index_iterator& other) const {
         return m_index != other.m_index;
      }

   private:
      constexpr bounded_index_iterator(int_index i) : m_index(i) {}
      int_index m_index = 0;
      friend class bounded_index_range<T, N>;
};

template<typename T, int_index N>
class bounded_index_range {
   public:
      constexpr bounded_index_range() : m_lower_bound_inclusive(0), m_upper_bound_exclusive(N) {}
      constexpr explicit bounded_index_range(int_index lower_bound_inclusive, int_index upper_bound_exclusive)
         : m_lower_bound_inclusive(lower_bound_inclusive < 0 ? 0 : lower_bound_inclusive >= N ? N - 1 : lower_bound_inclusive),
         m_upper_bound_exclusive(upper_bound_exclusive < 0 ? 0 : upper_bound_exclusive > N ? N : upper_bound_exclusive)
         {
         }

      [[nodiscard]] constexpr bounded_index_iterator<T, N> begin() const {
         return bounded_index_iterator<T, N>(m_lower_bound_inclusive);
      }

      [[nodiscard]] constexpr bounded_index_iterator<T, N> end() const {
         return bounded_index_iterator<T, N>(m_upper_bound_exclusive);
      }

   private:
      int_index m_lower_bound_inclusive;
      int_index m_upper_bound_exclusive;
};


template<typename T, int_index N>
class static_array {
   public:
      using bounded_index = bounded_index<T, N>;
      using iterator = T*;
      using const_iterator = const T*;
      using reference = T&;
      using const_reference = const T&;
      using pointer = T*;
      using const_pointer = const T*;

      [[nodiscard]] constexpr pointer data() {
         return &m_elements[0];
      }

      [[nodiscard]] constexpr const_pointer data() const {
         return &m_elements[0];
      }

      [[nodiscard]] constexpr iterator begin() {
         return &m_elements[0];
      }

      [[nodiscard]] constexpr const_iterator begin() const {
         return &m_elements[0];
      }

      [[nodiscard]] constexpr iterator end() {
         return &m_elements[N];
      }

      [[nodiscard]] constexpr const_iterator end() const {
         return &m_elements[N];
      }

      [[nodiscard]] constexpr reference operator[](bounded_index index) {
         return m_elements[index.get()];
      }

      [[nodiscard]] constexpr const_reference operator[](bounded_index index) const {
         return m_elements[index.get()];
      }

      template<int_index I>
         [[nodiscard]] constexpr reference at() {
            static_assert(I < N, "Index out of bounds");
            return m_elements[I];
         }

      template<int_index I>
         [[nodiscard]] constexpr const_reference at() const {
            static_assert(I < N, "Index out of bounds");
            return m_elements[I];
         }

      [[nodiscard]] static constexpr bounded_index_range<T, N> indices() {
         return bounded_index_range<T, N>();
      }

      [[nodiscard]] constexpr bool contains(const_reference value) const {
         for (int_index i = 0; i < N; ++i) {
            if (m_elements[i] == value) {
               return true;
            }
         }

         return false;
      }

      [[nodiscard]] constexpr bool find(const_reference value, bounded_index& out_index) const {
         for (int_index i = 0; i < N; ++i) {
            if (m_elements[i] == value) {
               out_index = bounded_index {i};
               return true;
            }
         }

         return false;
      }

      constexpr void set_everything(const_reference value) {
         for (int_index i = 0; i < N; ++i) {
            m_elements[i] = value;
         }
      }

      static consteval int_index get_length() {
         return N;
      }

      [[nodiscard]] constexpr reference x() requires (N > 0 && std::is_arithmetic_v<T>) {
         return m_elements[0];
      }

      [[nodiscard]] constexpr reference y() requires (N > 1 && std::is_arithmetic_v<T>) {
         return m_elements[1];
      }

      [[nodiscard]] constexpr reference z() requires (N > 2 && std::is_arithmetic_v<T>) {
         return m_elements[2];
      }

      [[nodiscard]] constexpr reference w() requires (N > 3 && std::is_arithmetic_v<T>) {
         return m_elements[3];
      }

      [[nodiscard]] constexpr const_reference x() const requires (N > 0 && std::is_arithmetic_v<T>) {
         return m_elements[0];
      }

      [[nodiscard]] constexpr const_reference y() const requires (N > 1 && std::is_arithmetic_v<T>) {
         return m_elements[1];
      }

      [[nodiscard]] constexpr const_reference z() const requires (N > 2 && std::is_arithmetic_v<T>) {
         return m_elements[2];
      }

      [[nodiscard]] constexpr const_reference w() const requires (N > 3 && std::is_arithmetic_v<T>) {
         return m_elements[3];
      }

      [[nodiscard]] constexpr reference element_unsafe(int_index index) {
         assert(index < N);
         return m_elements[index];
      }

      [[nodiscard]] constexpr reference element_failsafe_use_alternative(int_index index, reference alternative) {
         if (index >= N) {
            bug("Index out of range, returning alternative instead.");
            return alternative;
         }

         return m_elements[index];
      }

      [[nodiscard]] constexpr const_reference element_unsafe(int_index index) const {
         assert(index < N);
         return m_elements[index];
      }

      [[nodiscard]] constexpr const_reference element_failsafe_use_alternative(int_index index, const_reference alternative) const {
         if (index >= N) {
            bug("Index out of range, returning alternative instead.");
            return alternative;
         }

         return m_elements[index];
      }



      // This is deliberately made public so that array initializers can be used more efficiently.
      T m_elements[N];
};

template<typename T, int_index N>
class capped_array {
   public:
      static_assert(std::is_default_constructible_v<T>, "Capped array requires that the elements are default constructible.");
      using bounded_index = bounded_index<T, N>;
      using iterator = T*;
      using const_iterator = const T*;
      using reference = T&;
      using const_reference = const T&;
      using pointer = T*;
      using const_pointer = const T*;

      [[nodiscard]] constexpr pointer data() {
         return &m_elements[0];
      }

      [[nodiscard]] constexpr const_pointer data() const {
         return &m_elements[0];
      }

      [[nodiscard]] constexpr iterator begin() {
         return &m_elements[0];
      }

      [[nodiscard]] constexpr const_iterator begin() const {
         return &m_elements[0];
      }

      [[nodiscard]] constexpr iterator end() {
         return &m_elements[m_count];
      }

      [[nodiscard]] constexpr const_iterator end() const {
         return &m_elements[m_count];
      }

      [[nodiscard]] constexpr reference operator[](bounded_index index) {
         return m_elements[index.get()];
      }

      [[nodiscard]] constexpr const_reference operator[](bounded_index index) const {
         return m_elements[index.get()];
      }

      template<int_index I>
         [[nodiscard]] constexpr reference at() {
            static_assert(I < N, "Index out of bounds");
            return m_elements[I];
         }

      template<int_index I>
         [[nodiscard]] constexpr const_reference at() const {
            static_assert(I < N, "Index out of bounds");
            return m_elements[I];
         }

      [[nodiscard]] constexpr bounded_index_range<T, N> indices() {
         return bounded_index_range<T, N>(0, m_count);
      }

      [[nodiscard]] constexpr bool append(T&& value) {
         if (m_count >= N) [[unlikely]] {
            bug("Exceeded maximum capped array capacity of %lld", m_count);
            return false;
         }

         m_elements[m_count] = std::move(value);
         ++m_count;
         return true;
      }

      [[nodiscard]] constexpr int_index append(slice<const T> value) {
         int_index amount_to_append = value.get_length();
         int_index total_count = m_count + value.get_length();
         if (total_count > N) {
            int_index overflow = (total_count - N); 
            bug("Cannot append all %lld elements. Overflow. Maximum capacity is %lld, previous count is %lld. %lld cannot be appended.", value.get_length(), N, m_count, overflow);
            amount_to_append -= overflow;
         }

         for (int_index i = 0; i < amount_to_append; ++i) {
            m_elements[m_count + i] = value.element_unsafe(i);
         }

         m_count += amount_to_append;
         return amount_to_append;
      }

      constexpr void remove(bounded_index index) {
         if (index.get() >= m_count) [[unlikely]] {
            bug("Cannot remove outside the range of elements. Index attempted to remove was %lld. Count was %lld", index.get(), m_count);
            return;
         }

         --m_count;
         for (int_index i = index.get(); i < m_count; ++i) {
            m_elements[i] = std::move(m_elements[i + 1]);
         }
      }

      constexpr void remove_swap(bounded_index index) {
         if (index.get() >= m_count) [[unlikely]] {
            bug("Cannot remove outside the range of elements. Index attempted to remove was %lld. Count was %lld", index.get(), m_count);
            return;
         }

         --m_count;
         if (index.get() == m_count) {
            m_elements[index.get()] = T{};
            return;
         }

         m_elements[index.get()] = std::move(m_elements[m_count]); 
      }

      [[nodiscard]] constexpr bool contains(const_reference value) const {
         for (int_index i = 0; i < m_count; ++i) {
            if (m_elements[i] == value) {
               return true;
            }
         }

         return false;
      }

      [[nodiscard]] constexpr bool find(const_reference value, bounded_index& out_index) const {
         for (int_index i = 0; i < m_count; ++i) {
            if (m_elements[i] == value) {
               out_index = bounded_index{i};
               return true;
            }
         }

         return false;
      }

      [[nodiscard]] static consteval int_index get_capacity() {
         return N;
      }

      [[nodiscard]] constexpr int_index get_count() {
         return m_count;
      }


      constexpr void set_everything(const_reference value) {
         for (int_index i = 0; i < N; ++i) {
            m_elements[i] = value;
         }
      }

      constexpr void set_count(int_index count) {
         if (count > N) {
            bug("Cannot set count beyond the capacity of the capped array. Attempted to set count to %lld. Capacity was %lld.", count, N);
            count = N;
         }

         this->m_count = count;
      }

      [[nodiscard]] constexpr bool is_empty() const {
         return m_count == 0;
      }

      [[nodiscard]] constexpr bool is_full() const {
         return m_count == N;
      }

      [[nodiscard]] constexpr reference element_unsafe(int_index index) {
         assert(index < m_count);
         return m_elements[index];
      }

      [[nodiscard]] constexpr reference element_failsafe_use_alternative(int_index index, reference alternative) {
         if (index >= m_count) {
            bug("Index out of range, returning alternative instead.");
            return alternative;
         }

         return m_elements[index];
      }

      [[nodiscard]] constexpr const_reference element_unsafe(int_index index) const {
         assert(index < m_count);
         return m_elements[index];
      }

      [[nodiscard]] constexpr const_reference element_failsafe_use_alternative(int_index index, const_reference alternative) const {
         if (index >= m_count) {
            bug("Index out of range, returning alternative instead.");
            return alternative;
         }

         return m_elements[index];
      }

   private:
      T m_elements[N];
      int_index m_count;
};

template<typename T>
class slice {
   public:
      using iterator = T*;
      using const_iterator = const T*;
      using reference = T&;
      using const_reference = const T&;

      constexpr slice() : m_pointer(nullptr), m_length() {}

      explicit constexpr slice(T* pointer, int_index length) : m_pointer(pointer), m_length(length) {}

      template<int_index N>
      explicit constexpr slice(T (&elements)[N]) : m_pointer(&elements[0]), m_length(N) {}

      template<int_index N>
         requires (std::is_same_v<std::remove_cv_t<T>, char>)
      explicit constexpr slice(const char* elements) : m_pointer(elements),
         m_length(std::strlen(elements)) {}

      template<int_index N>
         requires (std::is_same_v<std::remove_cv_t<T>, char>)
      explicit constexpr slice(char* elements) : m_pointer(elements),
         m_length(std::strlen(elements)) {}

      template<std::contiguous_iterator It>
      explicit constexpr slice(It inclusive, It exclusive) : m_pointer(&*inclusive), m_length(as<int_index>(exclusive - inclusive)) {}

      operator slice<const T>() const {
         return { m_pointer, m_length };
      }

      [[nodiscard]] constexpr iterator begin() {
         return m_pointer;
      }

      [[nodiscard]] constexpr iterator end() {
         return m_pointer + m_length;
      }

      [[nodiscard]] constexpr const_iterator begin() const {
         return m_pointer;
      }

      [[nodiscard]] constexpr const_iterator end() const {
         return m_pointer + m_length;
      }

      [[nodiscard]] constexpr T* data() {
         return m_pointer;
      }

      [[nodiscard]] constexpr T* data() const {
         return m_pointer;
      }

      [[nodiscard]] constexpr int_index get_length() const {
         return m_length;
      }

      [[nodiscard]] constexpr reference element_unsafe(int_index i) {
         assert(i < m_length);
         return m_pointer[i];
      }

      [[nodiscard]] constexpr const_reference element_unsafe(int_index i) const {
         assert(i < m_length);
         return m_pointer[i];
      }

      [[nodiscard]] constexpr reference element_failsafe_use_alternative(int_index i, reference alternative) {
         if (i >= m_length) {
            bug("index out of range, returning alternative instead.");
            return alternative;
         }
         return m_pointer[i];
      }

      [[nodiscard]] constexpr const_reference element_failsafe_use_alternative(int_index i, const_reference alternative) const {
         if (i >= m_length) {
            bug("index out of range, returning alternative instead.");
            return alternative;
         }
         return m_pointer[i];
      }

   private:
      T* m_pointer;
      int_index m_length;
};

template<typename T>
class maybe {
public:
   constexpr maybe() : m_is_valid(false) {};
   constexpr ~maybe() {
      destroy_self();
   }

   constexpr explicit maybe(T&& value) : m_is_valid(true) {
      new (&m_memory) T(std::move(value));
   }
   
   constexpr explicit maybe(const T& value) : m_is_valid(true) {
      new (&m_memory) T(value);
   }

   constexpr maybe& operator=(T&& value) {
      destroy_self();
      new (&m_memory) T(std::move(value));
      m_is_valid = true;
      return *this;
   }

   constexpr maybe& operator=(const T& value) {
      destroy_self();
      new (&m_memory) T(value);
      m_is_valid = true;
      return *this;
   }

   [[nodiscard]] constexpr bool operator==(const T& other) const {
      if (!m_is_valid) {
         return false;
      }
      const T* value = reinterpret_cast<const T*>(&m_memory);
      return *value == other;
   }

   [[nodiscard]] constexpr bool operator!=(const T& other) const {
      if (!m_is_valid) {
         return true;
      }
      const T* value = reinterpret_cast<const T*>(&m_memory);
      return *value != other;
   }

   constexpr maybe(maybe&& other) {
      m_is_valid = false;
      if (other.m_is_valid) {
         m_is_valid = true;
         T* other_value = reinterpret_cast<T*>(&other.m_memory);
         new (&m_memory) T(std::move(*other_value));
         other.destroy_self();
      }
   }

   constexpr maybe(const maybe& other) {
      m_is_valid = false;
      if (other.m_is_valid) {
         m_is_valid = true;
         const T* other_value = reinterpret_cast<const T*>(&other.m_memory);
         new (&m_memory) T(*other_value);
      }
   }

   constexpr maybe& operator=(maybe&& other) {
      destroy_self();
      m_is_valid = false;
      if (other.m_is_valid) {
         m_is_valid = true;
         T* other_value = reinterpret_cast<T*>(&other.m_memory);
         new (&m_memory) T(std::move(*other_value));
         other.destroy_self();
      }
      return *this;
   }

   constexpr maybe& operator=(const maybe& other) {
      destroy_self();
      m_is_valid = false;
      if (other.m_is_valid) {
         m_is_valid = true;
         const T* other_value = reinterpret_cast<const T*>(&other.m_memory);
         new (&m_memory) T(*other_value);
         other.destroy_self();
      }
      return *this;
   }

   constexpr maybe& operator==(const maybe& other) const {
      if (m_is_valid != other.m_is_valid) {
         return false;
      }

      if (!m_is_valid) {
         return true;
      }

      const T* my_value = reinterpret_cast<const T*>(&m_memory);
      const T* other_value = reinterpret_cast<const T*>(&other.m_memory);
      return *my_value == *other_value;
   }

   constexpr maybe& operator!=(const maybe& other) const {
      if (m_is_valid != other.m_is_valid) {
         return true;
      }

      if (!m_is_valid) {
         return false;
      }

      const T* my_value = reinterpret_cast<const T*>(&m_memory);
      const T* other_value = reinterpret_cast<const T*>(&other.m_memory);
      return *my_value != *other_value;
   }

   [[nodiscard]] constexpr bool is_valid() const {
      return m_is_valid;
   }

   constexpr void clear() {
      destroy_self();
   }

   [[nodiscard]] constexpr T& get_value_failsafe_use_alternative(T& alternative) {
      if (!m_is_valid) {
         bug("Attempted to access a value inside of a maybe<> type while it was invalid, returning alternative instead.");
         return alternative;
      }
      T* value = reinterpret_cast<T*>(&m_memory);
      return *value;
   }

   [[nodiscard]] constexpr T& get_value_unsafe() {
      assert(m_is_valid);
      T* value = reinterpret_cast<T*>(&m_memory);
      return *value;
   }

   [[nodiscard]] constexpr const T& get_value_failsafe_use_alternative(const T& alternative) const {
      if (!m_is_valid) {
         bug("Attempted to access a value inside of a maybe<> type while it was invalid, returning alternative instead.");
         return alternative;
      }
      T* value = reinterpret_cast<T*>(&m_memory);
      return *value;
   }

   [[nodiscard]] constexpr const T& get_value_unsafe() const {
      assert(m_is_valid);
      T* value = reinterpret_cast<T*>(&m_memory);
      return *value;
   }

private:
   void destroy_self() {
      if (m_is_valid) {
         T* value = reinterpret_cast<T*>(&m_memory[0]);
         value->~T();
         m_is_valid = false;
      }
   }

   union {
      alignas(T) std::byte m_memory[sizeof(T)];

      // Unused, purely here so that the programmer can see the internals of "memory" in the debugger in a more human-readable way.
      T m_instance;
   };

   bool m_is_valid;
};

template<typename T>
class maybe<T&> {
   public:
      constexpr maybe() : m_pointer(nullptr) {}
      constexpr explicit maybe(T* pointer) : m_pointer(pointer) {}
      constexpr maybe(std::nullptr_t) : m_pointer(nullptr) {}
      constexpr explicit maybe(T& value) : m_pointer(&value) {}

      [[nodiscard]] constexpr bool operator==(std::nullptr_t) const {
         return m_pointer == nullptr;
      }

      [[nodiscard]] constexpr bool operator!=(std::nullptr_t) const {
         return m_pointer != nullptr;
      }

      [[nodiscard]] constexpr bool is_valid() const {
         return m_pointer != nullptr;
      }

      constexpr void clear() {
         m_pointer = nullptr;
      }

      [[nodiscard]] constexpr T& get_value_unsafe() {
         assert(m_pointer);
         return *m_pointer;
      }

      [[nodiscard]] constexpr const T& get_value_unsafe() const {
         assert(m_pointer);
         return *m_pointer;
      }

      [[nodiscard]] constexpr T& get_value_failsafe_use_alternative(T& alternative) {
         if (!m_pointer) {
            bug("Attempted to access a value inside of a maybe<> type while it was invalid, returning alternative instead.");
            return alternative;
         }

         return *m_pointer;
      }

      [[nodiscard]] constexpr const T& get_value_failsafe_use_alternative(const T& alternative) const {
         if (!m_pointer) {
            bug("Attempted to access a value inside of a maybe<> type while it was invalid, returning alternative instead.");
            return alternative;
         }

         return *m_pointer;
      }

   private:
      T* m_pointer;
};

template<std::invocable<> Func>
class defer {
   public:
      constexpr defer(Func&& function) : m_function(std::forward<Func>(function)) {}
      defer(const defer&) = delete;
      defer& operator=(const defer&) = delete;
      constexpr defer(defer&& other) = delete;
      constexpr defer& operator=(defer&& other) = delete;
      constexpr ~defer() {
         m_function();
      }

   private:
      Func m_function;
};

class arena {
   public:
      arena();
      ~arena();
      arena(arena&&) noexcept;
      arena(const arena&) = delete;
      arena& operator=(arena&&) noexcept;
      arena& operator=(const arena&) = delete;

      template<typename T, typename ... Args>
         requires (std::constructible_from<T, Args...>)
      [[nodiscard]] constexpr maybe<T&> allocate_memory_and_construct(Args&& ... args) {
         maybe<std::byte&> maybe_allocation = allocate_memory(alignof(T), sizeof(T));
         if (maybe_allocation.is_valid()) {
            return maybe<T&>(new (&maybe_allocation.get_value_unsafe()) T(std::forward(args)...)); 
         }

         return nullptr;
      }

      [[nodiscard]] constexpr maybe<std::byte&> allocate_memory(std::size_t alignment, size_t bytes);
      void reset();

   private:
      struct block {
         block* next;
         alignas(16) std::byte memory[1024 * 1024 * 30];
      };

      block* m_first;
      block* m_last;
      std::byte* m_bump_pointer;
};

