#pragma once
#include <cstring>
#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <utility>
#include <type_traits>

using int_index = std::int32_t;

template<typename T>
constexpr T min(T a, T b) {
    return (a < b) ? a : b;
}

template<typename T>
constexpr T max(T a, T b) {
    return (a > b) ? a : b;
}

template<typename T>
constexpr T clamp(T value, T min, T max) {
    return (value < min) ? min : (value > max) ? max : value;
}

namespace detail {
    struct unsafe_construct {};
}

template<int_index N>
class bounded_index {
public:
    constexpr bounded_index() = default;
    constexpr explicit bounded_index([[maybe_unused]] detail::unsafe_construct, int_index value) : value(value) {}

    static_assert(N > 0);
    constexpr int_index get() const { return value; }

    template<int_index I>
    static constexpr bounded_index create() {
        static_assert(I >= 0 and I < N, "index out of bounds");
        return bounded_index(I);
    }

private:
    int_index value = 0;
};

template<int_index N, int_index I>
constexpr bounded_index<N> create_bounded_index() {
    static_assert(I >= 0 and I < N, "index out of bounds");
    return bounded_index<N>(detail::unsafe_construct{}, I);
}

template<int_index N, bool reversed = false>
class bounded_index_iterator {
public:
    constexpr bounded_index_iterator() = default;
    constexpr bounded_index_iterator(int_index i) : i(i) {}
    operator int_index() const { return i; }

    static_assert(N > 0);
    using value_type = bounded_index<N>;

    value_type operator*() const {
        assert(i >= 0 and i < N);
        return value_type(detail::unsafe_construct{}, i);
    }

    bounded_index_iterator& operator++() {
        if constexpr (reversed) {
            --i;
        } else {
            ++i;
        }

        return *this;
    }

    bool operator==(const bounded_index_iterator& other) const { return i == other.i; }
    bool operator!=(const bounded_index_iterator& other) const { return i != other.i; }

private:
   int_index i = 0;
};

template<int_index N, bool reversed = false>
class bounded_index_range {
public:
    constexpr bounded_index_range() = default;
    constexpr bounded_index_range(int_index count) : count(count) {}

    using iterator = bounded_index_iterator<N, reversed>;
    iterator begin() const { return iterator(); }
    iterator end() const { return iterator(count); }
private:
    int_index count = N;
};

template<typename T, int_index N>
class static_array {
public:
    constexpr const T* begin() { return elements; }
    constexpr T* end() { return elements + N; }
    constexpr const T* begin() const { return elements; }
    constexpr const T* end() const { return elements + N; }

    constexpr T& operator[](bounded_index<N> bounded_index) { return elements[bounded_index.get()]; }
    constexpr const T& operator[](bounded_index<N> bounded_index) const { return elements[bounded_index.get()]; }
    constexpr bounded_index_range<N> get_bounded_index_range() const { return bounded_index_range<N>(N); }

    template<int_index I>
    constexpr T& at() {
        static_assert(0 <= I and I < N, "index out of bounds");
        return elements[I];
    }

    template<int_index I>
    constexpr const T& at() const {
        static_assert(0 <= I and I < N, "index out of bounds");
        return elements[I];
    }

    T elements[N];
};

template<typename T, typename Enum>
class enum_array {
public:
    static_assert(std::is_enum_v<Enum>, "Enum for enum_array must be an enum type");
    static constexpr int_index N = static_cast<int_index>(Enum::count);

    constexpr T* begin() { return elements; }
    constexpr T* end() { return elements + N; }
    constexpr const T* begin() const { return elements; }
    constexpr const T* end() const { return elements + N; }

    constexpr T& operator[](Enum e) {
        int_index index = static_cast<int_index>(e);
        assert(index < N);
        return elements[index];
    }
    constexpr const T& operator[](Enum e) const {
        int_index index = static_cast<int_index>(e);
        assert(index < N);
        return elements[index];
    }

    template<Enum e>
    constexpr T& at() {
        static_assert(static_cast<int_index>(e) >= 0 && static_cast<int_index>(e) < N, "index out of bounds");
        int_index index = static_cast<int_index>(e);
        return elements[index];
    }

    template<Enum e>
    constexpr const T& at() const {
        static_assert(static_cast<int_index>(e) >= 0 && static_cast<int_index>(e) < N, "index out of bounds");
        int_index index = static_cast<int_index>(e);
        return elements[index];
    }

    T elements[N];
};

template<typename Enum>
class enum_bitset {
public:
    static_assert(std::is_enum_v<Enum>, "Enum for enum_bitset must be an enum type");
    using int_enum = std::underlying_type_t<Enum>;

    constexpr enum_bitset() : value(0) {}
    constexpr explicit enum_bitset(int_enum value) : value(value) {}
    constexpr explicit enum_bitset(Enum e) : value(static_cast<int_enum>(e)) {}
    constexpr enum_bitset(std::initializer_list<Enum> e) : value(0) {
        for (Enum elem : e) {
            value |= static_cast<int_enum>(elem);
        }
    }
    constexpr enum_bitset operator|(Enum e) const {
        return enum_bitset(value | static_cast<int_enum>(e));
    }
    constexpr enum_bitset operator&(Enum e) const {
        return enum_bitset(value & static_cast<int_enum>(e));
    }
    constexpr enum_bitset operator^(Enum e) const {
        return enum_bitset(value ^ static_cast<int_enum>(e));
    }
    constexpr enum_bitset& operator|=(Enum e) {
        value |= static_cast<int_enum>(e);
        return *this;
    }
    constexpr enum_bitset& operator&=(Enum e) {
        value &= static_cast<int_enum>(e);
        return *this;
    }
    constexpr enum_bitset& operator^=(Enum e) {
        value ^= static_cast<int_enum>(e);
        return *this;
    }
    constexpr enum_bitset operator~() const {
        return enum_bitset(~value);
    }
    constexpr bool operator==(enum_bitset other) const {
        return value == other.value;
    }
    constexpr bool operator!=(enum_bitset other) const {
        return value != other.value;
    }
    constexpr bool operator<(enum_bitset other) const {
        return value < other.value;
    }
    constexpr bool operator>(enum_bitset other) const {
        return value > other.value;
    }
    constexpr bool operator<=(enum_bitset other) const {
        return value <= other.value;
    }
    constexpr bool operator>=(enum_bitset other) const {
        return value >= other.value;
    }
    constexpr enum_bitset operator|(enum_bitset other) const {
        return enum_bitset(value | other.value);
    }
    constexpr enum_bitset& operator|=(enum_bitset other) {
        value |= other.value;
        return *this;
    }
    constexpr enum_bitset operator&(enum_bitset other) const {
        return enum_bitset(value & other.value);
    }
    constexpr enum_bitset& operator&=(enum_bitset other) {
        value &= other.value;
        return *this;
    }
    constexpr enum_bitset operator^(enum_bitset other) const {
        return enum_bitset(value ^ other.value);
    }
    constexpr enum_bitset& operator^=(enum_bitset other) {
        value ^= other.value;
        return *this;
    }
    constexpr int_enum get_value() const {
        return value;
    }
    constexpr bool test(Enum e) const {
        return (value & static_cast<int_enum>(e)) != 0;
    }
    constexpr void set(Enum e) {
        value |= static_cast<int_enum>(e);
    }
    constexpr void unset(Enum e) {
        value &= ~static_cast<int_enum>(e);
    }
    constexpr void clear() {
        value = 0;
    }
    constexpr bool contains_any(enum_bitset other) const {
        return (value & other.value) != 0;
    }
    constexpr bool contains_all(enum_bitset other) const {
        return (value & other.value) == other.value;
    }
private:
    int_enum value;
};

template<typename T, int_index N>
class bounded_array_raii;

template<typename T, int_index N>
   requires (std::is_trivially_copyable_v<T> and std::is_trivially_destructible_v<T>)
class bounded_array_raii<T, N> {
public:

    constexpr bounded_array_raii() : count(0) {};
    constexpr T* get_pointer_to_elements() { return reinterpret_cast<T*>(data); }
    constexpr const T* get_pointer_to_elements() const { return reinterpret_cast<const T*>(data); }

protected:
   int_index count = 0;
   union {
       alignas(alignof(T)) std::uint8_t data[N * sizeof(T)];
       T elements_for_debugger[N];
   };
};

template<typename T, int_index N>
   requires (!std::is_trivially_copyable_v<T> or !std::is_trivially_destructible_v<T>)
class bounded_array_raii<T, N> {
public:
    constexpr T* get_pointer_to_elements() { return reinterpret_cast<T*>(data); }
    constexpr const T* get_pointer_to_elements() const { return reinterpret_cast<const T*>(data); }

    constexpr bounded_array_raii() : count(0) {};
    constexpr ~bounded_array_raii() {
        if constexpr (!std::is_trivially_destructible_v<T>) {
            T* elements = get_pointer_to_elements();
            for (int_index i = 0; i < count; ++i) {
                elements[i].~T();
            }
        }
   }

   constexpr bounded_array_raii(const bounded_array_raii& other) {
      if constexpr (!std::is_trivially_copyable_v<T>) {
          count = other.count;
          T* elements = get_pointer_to_elements();
          const T* other_elements = other.get_pointer_to_elements();
          for (int_index i = 0; i < count; ++i) {
              new (elements + i) T(other_elements[i]);
          }
      } else {
          count = other.count;
          std::memcpy(get_pointer_to_elements(), other.get_pointer_to_elements(), count * sizeof(T));
      }
   }

   constexpr bounded_array_raii(bounded_array_raii&& other) noexcept {
       static_assert(std::is_nothrow_move_constructible_v<T>);
       if constexpr (!std::is_trivially_move_constructible_v<T>) {
           count = other.count;
           T* elements = get_pointer_to_elements();
           const T* other_elements = other.get_pointer_to_elements();
           for (int_index i = 0; i < count; ++i) {
               new (elements + i) T(std::move(other_elements[i]));
           }
       } else {
          count = other.count;
          std::memcpy(get_pointer_to_elements(), other.get_pointer_to_elements(), count * sizeof(T));
          std::memset(get_pointer_to_elements(), 0, count * sizeof(T));
       }
       other.count = 0;
   }

   constexpr bounded_array_raii& operator=(bounded_array_raii&& other) noexcept {
       static_assert(std::is_nothrow_move_assignable_v<T>);
       if (&other == this) {
           return *this;
       }
       if constexpr (!std::is_trivially_destructible_v<T>) {
           if (count) {
               T* elements = get_pointer_to_elements();
               for (int_index i = 0; i < count; ++i) {
                   elements[i].~T();
               }
           }
       }
       if constexpr (!std::is_trivially_move_assignable_v<T>) {
           count = other.count;
           T* elements = get_pointer_to_elements();
           const T* other_elements = other.get_pointer_to_elements();
           for (int_index i = 0; i < count; ++i) {
               elements[i] = std::move(other_elements[i]);
           }
       }
       else {
          count = other.count;
          std::memcpy(get_pointer_to_elements(), other.get_pointer_to_elements(), count * sizeof(T));
          std::memset(get_pointer_to_elements(), 0, count * sizeof(T));
       }
       other.count = 0;
       return *this;
   }

   constexpr bounded_array_raii& operator=(const bounded_array_raii& other) {
       if (&other == this) {
           return *this;
       }
       if constexpr (!std::is_trivially_destructible_v<T>) {
           if (count) {
               T* elements = get_pointer_to_elements();
               for (int_index i = 0; i < count; ++i) {
                   elements[i].~T();
               }
           }
       }
       if constexpr (!std::is_trivially_copy_assignable_v<T>) {
           count = other.count;
           T* elements = get_pointer_to_elements();
           const T* other_elements = other.get_pointer_to_elements();
           for (int_index i = 0; i < count; ++i) {
               elements[i] = other_elements[i];
           }
       }
       else {
           count = other.count;
           std::memcpy(get_pointer_to_elements(), other.get_pointer_to_elements(), count * sizeof(T));
       }
       return *this;
   }

protected:
   int_index count = 0;
   union {
      alignas(alignof(T)) std::uint8_t data[N * sizeof(T)];
      T elements_for_debugger[N];
   };
};

enum class remove_kind {
    swap_with_last_element,
    shift_other_elements_down,
};

template<typename T, int_index N>
class bounded_array : bounded_array_raii<T, N> {
public:
    static constexpr int_index capacity = N;

    constexpr const T& operator[](bounded_index<N> bounded_index) const {
        const int_index i = bounded_index.get();
        assert(i < this->count);
        const T* ptr = this->get_pointer_to_elements();
        return ptr[i];
    }

    constexpr T& operator[](bounded_index<N> bounded_index) {
        const int_index i = bounded_index.get();
        assert(i < this->count);
        T* ptr = this->get_pointer_to_elements();
        return ptr[i];
    }

    constexpr T* begin() { return this->get_pointer_to_elements(); }
    constexpr T* end() { return this->get_pointer_to_elements() + this->count; }
    constexpr const T* begin() const { return this->get_pointer_to_elements(); }
    constexpr const T* end() const { return this->get_pointer_to_elements() + this->count; }
    constexpr int_index get_count() const { return this->count; }
    constexpr int_index get_capacity() const { return N; }
    constexpr bool is_empty() const { return this->count == 0; }
    constexpr bool is_full() const { return this->count == N; }
    constexpr bounded_index_range<N> get_index_range() const { return bounded_index_range<N>(this->count); }
    constexpr bounded_index_range<N, true> get_reverse_index_range() const { return bounded_index_range<N, true>(this->count); }

    template<int_index I>
    constexpr T& at() {
        static_assert(I < N, "index out of bounds");
        assert(I < this->count);
        T* ptr = this->get_pointer_to_elements();
        return ptr[I];
    }

    template<int_index I>
    constexpr const T& at() const {
        static_assert(I < N, "index out of bounds");
        assert(I < this->count);
        const T* ptr = this->get_pointer_to_elements();
        return ptr[I];
    }

    constexpr bool append(T&& value) {
        assert(this->count < N);
        if (this->count < N) {
            T* ptr = this->get_pointer_to_elements();
            new (ptr + this->count) T(std::move(value));
            ++this->count;
            return true;
        }

        return false;
    }

    constexpr T pop() {
        assert(this->count > 0);
        if (this->count == 0) {
            return T();
        }

        T* ptr = this->get_pointer_to_elements();
        T value = std::move(ptr[this->count - 1]);
        ptr[this->count - 1].~T();
        --this->count;
        return value;
    }

    constexpr bool remove(bounded_index<N> bounded_index, remove_kind kind = remove_kind::shift_other_elements_down) {
        const int_index i = bounded_index.get();
        assert(i < this->count);
        if (i >= this->count) {
            return false;
        }

        T* ptr = this->get_pointer_to_elements();
        ptr[i].~T();
        --this->count;
        if (i != this->count) {
           if (kind == remove_kind::swap_with_last_element) {
              new (ptr + i) T(std::move(ptr[this->count]));
              ptr[this->count].~T();
           } else {
              for (int_index j = i; j < this->count; ++j) {
                 new (ptr + j) T(std::move(ptr[j + 1]));
                 ptr[j + 1].~T();
              }
           }
        }

        return true;
    }

    constexpr bool contains(const T& value) const {
        const T* ptr = this->get_pointer_to_elements();
        for (int_index i = 0; i < this->count; ++i) {
            if (ptr[i] == value) {
                return true;
            }
        }
        return false;
    }

    constexpr bool find(const T& value, bounded_index<N>& out_index) const {
        const T* ptr = this->get_pointer_to_elements();
        for (int_index i = 0; i < this->count; ++i) {
            if (ptr[i] == value) {
                out_index = bounded_index<N>(detail::unsafe_construct{}, i);
                return true;
            }
        }

        out_index = bounded_index<N>();
        return false;
    }
};
