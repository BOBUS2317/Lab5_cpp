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

// Владелец одного объекта. Удалитель не должен выбрасывать исключения.
template <class T, class Deleter = DefaultDelete<T>>
class UniquePtr {
    static_assert(!std::is_array_v<T>, "Use a single-object type");
    static_assert(!std::is_reference_v<Deleter>, "Store the deleter by value");
    static_assert(std::is_nothrow_move_constructible_v<Deleter>);
    static_assert(std::is_nothrow_move_assignable_v<Deleter>);
    static_assert(std::is_nothrow_swappable_v<Deleter>);

public:
    UniquePtr() noexcept : deleter_(), ptr_(nullptr) {
        static_assert(std::is_nothrow_default_constructible_v<Deleter>);
    }

    explicit UniquePtr(T* ptr) noexcept
        : deleter_(), ptr_(ptr) {
        static_assert(std::is_nothrow_default_constructible_v<Deleter>,
                      "The default deleter construction must not throw");
    }

    UniquePtr(T* ptr, Deleter deleter) noexcept
        : deleter_(std::move(deleter)), ptr_(ptr) {}

    ~UniquePtr() noexcept {
        reset();
    }

    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept
        : deleter_(std::move(other.deleter_)), ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            // Сначала освобождаем старый ресурс его собственным удалителем.
            reset();
            deleter_ = std::move(other.deleter_);
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    T* get() const noexcept {
        return ptr_;
    }

    T* release() noexcept {
        T* result = ptr_;
        ptr_ = nullptr;
        return result;
    }

    void reset(T* ptr = nullptr) noexcept {
        if (ptr_ == ptr) {
            return;
        }
        T* old = ptr_;
        ptr_ = ptr;
        if (old != nullptr) {
            deleter_(old);
        }
    }

    void swap(UniquePtr& other) noexcept {
        using std::swap;
        swap(deleter_, other.deleter_);
        swap(ptr_, other.ptr_);
    }

    T& operator*() const noexcept {
        return *ptr_;
    }
    T* operator->() const noexcept {
        return ptr_;
    }
    explicit operator bool() const noexcept {
        return ptr_ != nullptr;
    }

private:
    Deleter deleter_;
    T* ptr_;
};

template <class T, class D>
void swap(UniquePtr<T, D>& left, UniquePtr<T, D>& right) noexcept {
    left.swap(right);
}

} // namespace lab5
