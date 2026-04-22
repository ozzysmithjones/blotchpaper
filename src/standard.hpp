#pragma once
#include <cstddef>
#include <cstdint>
#include <cassert>
#include <cstring>
#include <iterator>
#include <type_traits>
#include <concepts>

// using std::ptrdiff_t instead of size_t for indexing (signed).
// The extra range with unsigned is almost unnecessary and signed arithmetic can be less bug-prone sometimes.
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
         return index;
      }

      template<int_index I>
         constexpr void set() {
            static_assert(I < N, "Cannot set a bounded index to an index that is out of bounds at compile time.");
            index = I;
         }

      template<int_index I>
      [[nodiscard]] static consteval bounded_index<T, N> create() {
         static_assert(I < N, "Cannot create a bounded index with an index that is out of bounds at compile time.");
         bounded_index<T, N> index;
         index.index = I;
         return index;
      }

   private:
      constexpr bounded_index(int_index i) : index(i) {}
      int_index index = 0;

      friend class static_array<T, N>;
      friend class capped_array<T, N>;
      friend class bounded_index_iterator<T, N>;
};

template<typename T, int_index N>
class bounded_index_iterator {
   public:
      [[nodiscard]] constexpr bounded_index<T, N> operator*() {
         assert(index < N);
         return bounded_index<T, N>(index);
      }

      constexpr bounded_index_iterator& operator++() {
         ++index;
         return *this;
      }

      [[nodiscard]] constexpr bool operator==(const bounded_index_iterator& other) const {
         return index == other.index;
      }

      [[nodiscard]] constexpr bool operator!=(const bounded_index_iterator& other) const {
         return index != other.index;
      }

   private:
      constexpr bounded_index_iterator(int_index i) : index(i) {}
      int_index index = 0;
      friend class bounded_index_range<T, N>;
};

template<typename T, int_index N>
class bounded_index_range {
   public:
      constexpr bounded_index_range() : lower_bound_inclusive(0), upper_bound_exclusive(N) {}
      constexpr explicit bounded_index_range(int_index lower_bound_inclusive, int_index upper_bound_exclusive)
         : lower_bound_inclusive(lower_bound_inclusive < 0 ? 0 : lower_bound_inclusive >= N ? N - 1 : lower_bound_inclusive),
         upper_bound_exclusive(upper_bound_exclusive < 0 ? 0 : upper_bound_exclusive > N ? N : upper_bound_exclusive)
         {
         }

      [[nodiscard]] constexpr bounded_index_iterator<T, N> begin() const {
         return bounded_index_iterator<T, N>(lower_bound_inclusive);
      }

      [[nodiscard]] constexpr bounded_index_iterator<T, N> end() const {
         return bounded_index_iterator<T, N>(upper_bound_exclusive);
      }

   private:
      int_index lower_bound_inclusive;
      int_index upper_bound_exclusive;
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
         return &elements[0];
      }

      [[nodiscard]] constexpr const_pointer data() const {
         return &elements[0];
      }

      [[nodiscard]] constexpr iterator begin() {
         return &elements[0];
      }

      [[nodiscard]] constexpr const_iterator begin() const {
         return &elements[0];
      }

      [[nodiscard]] constexpr iterator end() {
         return &elements[N];
      }

      [[nodiscard]] constexpr const_iterator end() const {
         return &elements[N];
      }

      [[nodiscard]] constexpr reference operator[](bounded_index index) {
         return elements[index.get()];
      }

      [[nodiscard]] constexpr const_reference operator[](bounded_index index) const {
         return elements[index.get()];
      }

      template<int_index I>
         [[nodiscard]] constexpr reference at() {
            static_assert(I < N, "Index out of bounds");
            return elements[I];
         }

      template<int_index I>
         [[nodiscard]] constexpr const_reference at() const {
            static_assert(I < N, "Index out of bounds");
            return elements[I];
         }

      [[nodiscard]] static constexpr bounded_index_range<T, N> indices() {
         return bounded_index_range<T, N>();
      }

      [[nodiscard]] constexpr bool contains(const_reference value) const {
         for (int_index i = 0; i < N; ++i) {
            if (elements[i] == value) {
               return true;
            }
         }

         return false;
      }

      [[nodiscard]] constexpr bool find(const_reference value, bounded_index& out_index) const {
         for (int_index i = 0; i < N; ++i) {
            if (elements[i] == value) {
               out_index = bounded_index {i};
               return true;
            }
         }

         return false;
      }

      static consteval int_index get_length() {
         return N;
      }

      // This is deliberately made public so that array initializers can be used more efficiently.
      T elements[N];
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
         return &elements[0];
      }

      [[nodiscard]] constexpr const_pointer data() const {
         return &elements[0];
      }

      [[nodiscard]] constexpr iterator begin() {
         return &elements[0];
      }

      [[nodiscard]] constexpr const_iterator begin() const {
         return &elements[0];
      }

      [[nodiscard]] constexpr iterator end() {
         return &elements[count];
      }

      [[nodiscard]] constexpr const_iterator end() const {
         return &elements[count];
      }

      [[nodiscard]] constexpr reference operator[](bounded_index index) {
         return elements[index.get()];
      }

      [[nodiscard]] constexpr const_reference operator[](bounded_index index) const {
         return elements[index.get()];
      }

      template<int_index I>
         [[nodiscard]] constexpr reference at() {
            static_assert(I < N, "Index out of bounds");
            return elements[I];
         }

      template<int_index I>
         [[nodiscard]] constexpr const_reference at() const {
            static_assert(I < N, "Index out of bounds");
            return elements[I];
         }

      [[nodiscard]] constexpr bounded_index_range<T, N> indices() {
         return bounded_index_range<T, N>(0, count);
      }

      [[nodiscard]] constexpr bool append(T&& value) {
         if (count >= N) [[unlikely]] {
            bug("Exceeded maximum capped array capacity of %lld", count);
            return false;
         }

         elements[count] = std::move(value);
         ++count;
         return true;
      }

      [[nodiscard]] constexpr int_index append(slice<const T> value) {
         int_index amount_to_append = value.get_length();
         int_index total_count = count + value.get_length();
         if (total_count > N) {
            int_index overflow = (total_count - N); 
            bug("Cannot append all %lld elements. Overflow. Maximum capacity is %lld, previous count is %lld. %lld cannot be appended.", value.get_length(), N, count, overflow);
            amount_to_append -= overflow;
         }

         for (int_index i = 0; i < amount_to_append; ++i) {
            elements[count + i] = std::move(value.element_unsafe(i));
         }

         count += amount_to_append;
         return amount_to_append;
      }

      constexpr void remove(bounded_index index) {
         if (index.get() >= count) [[unlikely]] {
            bug("Cannot remove outside the range of elements. Index attempted to remove was %lld. Count was %lld", index.get(), count);
            return;
         }

         --count;
         for (int_index i = index.get(); i < count; ++i) {
            elements[i] = std::move(elements[i + 1]);
         }
      }

      constexpr void remove_swap(bounded_index index) {
         if (index.get() >= count) [[unlikely]] {
            bug("Cannot remove outside the range of elements. Index attempted to remove was %lld. Count was %lld", index.get(), count);
            return;
         }

         --count;
         if (index.get() == count) {
            elements[index.get()] = T{};
            return;
         }

         elements[index.get()] = std::move(elements[count]); 
      }

      [[nodiscard]] constexpr bool contains(const_reference value) const {
         for (int_index i = 0; i < count; ++i) {
            if (elements[i] == value) {
               return true;
            }
         }

         return false;
      }

      [[nodiscard]] constexpr bool find(const_reference value, bounded_index& out_index) const {
         for (int_index i = 0; i < count; ++i) {
            if (elements[i] == value) {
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
         return count;
      }

      constexpr void set_count(int_index count) {
         if (count > N) {
            bug("Cannot set count beyond the capacity of the capped array. Attempted to set count to %lld. Capacity was %lld.", count, N);
            count = N;
         }

         this->count = count;
      }

      [[nodiscard]] constexpr bool is_empty() const {
         return count == 0;
      }

      [[nodiscard]] constexpr bool is_full() const {
         return count == N;
      }

   private:
      T elements[N];
      int_index count;
};

template<typename T>
class slice {
   public:
      using iterator = T*;
      using const_iterator = const T*;
      using reference = T&;
      using const_reference = const T&;

      constexpr slice() : pointer(nullptr), length() {}

      constexpr slice(T* pointer, int_index length) : pointer(pointer), length(length) {}

      template<int_index N>
      constexpr slice(T (&elements)[N]) : pointer(&elements[0]), length(N) {}

      template<int_index N>
         requires (std::is_same_v<std::remove_cv_t<T>, char>)
      constexpr slice(const char* elements) : pointer(elements),
         length(std::strlen(elements)) {}

      template<int_index N>
         requires (std::is_same_v<std::remove_cv_t<T>, char>)
      constexpr slice(char* elements) : pointer(elements),
         length(std::strlen(elements)) {}


      template<std::contiguous_iterator It>
      constexpr slice(It inclusive, It exclusive) : pointer(&*inclusive), length(as<int_index>(exclusive - inclusive)) {}

      operator slice<const T>() const {
         return { pointer, length };
      }

      [[nodiscard]] constexpr iterator begin() {
         return pointer;
      }

      [[nodiscard]] constexpr iterator end() {
         return pointer + length;
      }

      [[nodiscard]] constexpr const_iterator begin() const {
         return pointer;
      }

      [[nodiscard]] constexpr const_iterator end() const {
         return pointer + length;
      }

      [[nodiscard]] constexpr T* data() {
         return pointer;
      }

      [[nodiscard]] constexpr T* data() const {
         return pointer;
      }

      [[nodiscard]] constexpr int_index get_length() const {
         return length;
      }

      [[nodiscard]] constexpr reference element_unsafe(int_index i) {
         assert(i < length);
         return pointer[i];
      }

      [[nodiscard]] constexpr const_reference element_unsafe(int_index i) const {
         assert(i < length);
         return pointer[i];
      }

      [[nodiscard]] constexpr reference element_failsafe_use_alternative(int_index i, reference alternative) {
         if (i >= length) {
            bug("index out of range, returning alternative instead.");
            return alternative;
         }
         return pointer[i];
      }

      [[nodiscard]] constexpr const_reference element_failsafe_use_alternative(int_index i, const_reference alternative) const {
         if (i >= length) {
            bug("index out of range, returning alternative instead.");
            return alternative;
         }
         return pointer[i];
      }

   private:
      T* pointer;
      int_index length;
};

template<typename T>
class maybe {
public:
   constexpr maybe() : is_valid(false) {};
   constexpr ~maybe() {
      destroy_self();
   }

   constexpr explicit maybe(T&& value) : is_valid(true) {
      new (&memory) T(std::move(value));
   }
   
   constexpr explicit maybe(const T& value) : is_valid(true) {
      new (&memory) T(value);
   }

   constexpr maybe& operator=(T&& value) {
      destroy_self();
      new (&memory) T(std::move(value));
      is_valid = true;
      return *this;
   }

   constexpr maybe& operator=(const T& value) {
      destroy_self();
      new (&memory) T(value);
      is_valid = true;
      return *this;
   }

   [[nodiscard]] constexpr bool operator==(const T& other) const {
      if (!is_valid) {
         return false;
      }
      const T* value = reinterpret_cast<const T*>(&memory);
      return *value == other;
   }

   [[nodiscard]] constexpr bool operator!=(const T& other) const {
      if (!is_valid) {
         return true;
      }
      const T* value = reinterpret_cast<const T*>(&memory);
      return *value != other;
   }

   constexpr maybe(maybe&& other) {
      is_valid = false;
      if (other.is_valid) {
         is_valid = true;
         T* other_value = reinterpret_cast<T*>(&other.memory);
         new (&memory) T(std::move(*other_value));
         other.destroy_self();
      }
   }

   constexpr maybe(const maybe& other) {
      is_valid = false;
      if (other.is_valid) {
         is_valid = true;
         const T* other_value = reinterpret_cast<const T*>(&other.memory);
         new (&memory) T(*other_value);
      }
   }

   constexpr maybe& operator=(maybe&& other) {
      destroy_self();
      is_valid = false;
      if (other.is_valid) {
         is_valid = true;
         T* other_value = reinterpret_cast<T*>(&other.memory);
         new (&memory) T(std::move(*other_value));
         other.destroy_self();
      }
      return *this;
   }

   constexpr maybe& operator=(const maybe& other) {
      destroy_self();
      is_valid = false;
      if (other.is_valid) {
         is_valid = true;
         const T* other_value = reinterpret_cast<const T*>(&other.memory);
         new (&memory) T(*other_value);
         other.destroy_self();
      }
      return *this;
   }

   constexpr maybe& operator==(const maybe& other) const {
      if (is_valid != other.is_valid) {
         return false;
      }

      if (!is_valid) {
         return true;
      }

      const T* my_value = reinterpret_cast<const T*>(&memory);
      const T* other_value = reinterpret_cast<const T*>(&other.memory);
      return *my_value == *other_value;
   }

   constexpr maybe& operator!=(const maybe& other) const {
      if (is_valid != other.is_valid) {
         return true;
      }

      if (!is_valid) {
         return false;
      }

      const T* my_value = reinterpret_cast<const T*>(&memory);
      const T* other_value = reinterpret_cast<const T*>(&other.memory);
      return *my_value != *other_value;
   }

   [[nodiscard]] constexpr bool valid() const {
      return is_valid;
   }

   constexpr void clear() {
      destroy_self();
   }

   [[nodiscard]] constexpr T& get_value_failsafe_use_alternative(T& alternative) {
      if (!is_valid) {
         bug("Attempted to access a value inside of a maybe<> type while it was invalid, returning alternative instead.");
         return alternative;
      }
      T* value = reinterpret_cast<T*>(&memory);
      return *value;
   }

   [[nodiscard]] constexpr T& get_value_unsafe() {
      assert(is_valid);
      T* value = reinterpret_cast<T*>(&memory);
      return *value;
   }

   [[nodiscard]] constexpr const T& get_value_failsafe_use_alternative(const T& alternative) const {
      if (!is_valid) {
         bug("Attempted to access a value inside of a maybe<> type while it was invalid, returning alternative instead.");
         return alternative;
      }
      T* value = reinterpret_cast<T*>(&memory);
      return *value;
   }

   [[nodiscard]] constexpr const T& get_value_unsafe() const {
      assert(is_valid);
      T* value = reinterpret_cast<T*>(&memory);
      return *value;
   }

private:
   void destroy_self() {
      if (is_valid) {
         T* value = reinterpret_cast<T*>(&memory[0]);
         value->~T();
         is_valid = false;
      }
   }

   union {
      alignas(T) std::byte memory[sizeof(T)];

      // Unused, purely here so that the programmer can see the internals of "memory" in the debugger in a more human-readable way.
      T instance;
   };

   bool is_valid;
};


template<typename T>
class maybe<T&> {
   public:
      constexpr maybe() : pointer(nullptr) {}
      constexpr maybe(std::nullptr_t) : pointer(nullptr) {}
      constexpr explicit maybe(T& value) : pointer(&value) {}
      constexpr maybe& operator=(T& value) {
         pointer = &value;
         return *this;
      }

      [[nodiscard]] constexpr bool operator==(const T& value) const {
         return pointer == &value;
      }

      [[nodiscard]] constexpr bool operator!=(const T& value) const {
         return pointer != &value;
      }

      [[nodiscard]] constexpr bool operator==(std::nullptr_t) const {
         return pointer == nullptr;
      }

      [[nodiscard]] constexpr bool operator!=(std::nullptr_t) const {
         return pointer != nullptr;
      }

      [[nodiscard]] constexpr bool valid() const {
         return pointer != nullptr;
      }

      constexpr void clear() {
         pointer = nullptr;
      }

      [[nodiscard]] constexpr T& get_value_unsafe() {
         assert(pointer);
         return *pointer;
      }

      [[nodiscard]] constexpr const T& get_value_unsafe() const {
         assert(pointer);
         return *pointer;
      }

      [[nodiscard]] constexpr T& get_value_failsafe_use_alternative(T& alternative) {
         if (!pointer) {
            bug("Attempted to access a value inside of a maybe<> type while it was invalid, returning alternative instead.");
            return alternative;
         }

         return *pointer;
      }

      [[nodiscard]] constexpr const T& get_value_failsafe_use_alternative(const T& alternative) const {
         if (!pointer) {
            bug("Attempted to access a value inside of a maybe<> type while it was invalid, returning alternative instead.");
            return alternative;
         }

         return *pointer;
      }

   private:
      T* pointer;
};

