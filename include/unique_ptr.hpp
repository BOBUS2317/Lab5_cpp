#pragma once

#include <type_traits>
#include <utility>

namespace lab5 {

template <class T>
struct DefaultDelete {
    void operator()(T* ptr) const noexcept {
        static_assert(sizeof(T) > 0, "Deletion requires a complete type");
        delete ptr;
    }
};

// Single-object ownership. Deleter invocation must not throw.
template <class T, class Deleter = DefaultDelete<T>>
class UniquePtr {
    static_assert(!std::is_array_v<T>, "Use a single-object type");
    static_assert(!std::is_reference_v<Deleter>, "Store the deleter by value");
    static_assert(std::is_nothrow_move_constructible_v<Deleter>);
    static_assert(std::is_nothrow_move_assignable_v<Deleter>);
    static_assert(std::is_nothrow_swappable_v<Deleter>);

public:
    UniquePtr() noexcept(std::is_nothrow_default_constructible_v<Deleter>)
        : deleter_(), ptr_(nullptr) {}

    explicit UniquePtr(T* ptr) noexcept(std::is_nothrow_default_constructible_v<Deleter>)
        : deleter_(), ptr_(ptr) {
        static_assert(std::is_nothrow_default_constructible_v<Deleter>,
                      "The default deleter construction must not throw");
    }

    UniquePtr(T* ptr, Deleter deleter) noexcept
        : deleter_(std::move(deleter)), ptr_(ptr) {}

    ~UniquePtr() noexcept { reset(); }

    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept
        : deleter_(std::move(other.deleter_)), ptr_(other.release()) {}

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            // The old resource must be destroyed with the OLD deleter.
            reset();
            deleter_ = std::move(other.deleter_);
            ptr_ = other.release();
        }
        return *this;
    }

    [[nodiscard]] T* get() const noexcept { return ptr_; }

    [[nodiscard]] T* release() noexcept {
        return std::exchange(ptr_, nullptr);
    }

    void reset(T* ptr = nullptr) noexcept {
        // A deliberate extension: reset(get()) is harmless.
        if (ptr_ != ptr) {
            T* old = std::exchange(ptr_, ptr);
            if (old) {
                deleter_(old);
            }
        }
    }

    void swap(UniquePtr& other) noexcept {
        using std::swap;
        swap(deleter_, other.deleter_);
        swap(ptr_, other.ptr_);
    }

    T& operator*() const noexcept { return *ptr_; }
    T* operator->() const noexcept { return ptr_; }
    explicit operator bool() const noexcept { return ptr_ != nullptr; }

private:
    Deleter deleter_;
    T* ptr_;
};

template <class T, class D>
void swap(UniquePtr<T, D>& left, UniquePtr<T, D>& right) noexcept {
    left.swap(right);
}

} // namespace lab5
