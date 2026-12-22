#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

namespace lab5 {

template <class T>
class SharedPtr {
    static_assert(!std::is_array_v<T>, "Use a single-object type");

    struct ControlBlock {
        std::size_t owners = 1;
        T* object;
        void (*deleter)(T*) noexcept;

        ~ControlBlock() noexcept { deleter(object); }
    };

    static void delete_object(T* ptr) noexcept {
        static_assert(sizeof(T) > 0, "Deletion requires a complete type");
        delete ptr;
    }

public:
    SharedPtr() noexcept = default;

    explicit SharedPtr(T* ptr) : ptr_(ptr) {
        if (ptr_) {
            try {
                control_ = new ControlBlock{1, ptr_, &delete_object};
            } catch (...) {
                // Construction has not completed: our destructor will not run.
                delete_object(ptr_);
                throw;
            }
        }
    }

    SharedPtr(const SharedPtr& other) noexcept
        : ptr_(other.ptr_), control_(other.control_) {
        if (control_) {
            ++control_->owners;
        }
    }

    SharedPtr& operator=(const SharedPtr& other) noexcept {
        SharedPtr(other).swap(*this);
        return *this;
    }

    SharedPtr(SharedPtr&& other) noexcept
        : ptr_(std::exchange(other.ptr_, nullptr)),
          control_(std::exchange(other.control_, nullptr)) {}

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        if (this != &other) {
            SharedPtr(std::move(other)).swap(*this);
        }
        return *this;
    }

    ~SharedPtr() noexcept {
        if (control_ && --control_->owners == 0) {
            delete control_;
        }
    }

    [[nodiscard]] T* get() const noexcept { return ptr_; }
    [[nodiscard]] std::size_t use_count() const noexcept {
        return control_ ? control_->owners : 0;
    }

    void reset() noexcept { SharedPtr().swap(*this); }

    void swap(SharedPtr& other) noexcept {
        using std::swap;
        swap(ptr_, other.ptr_);
        swap(control_, other.control_);
    }

    T& operator*() const noexcept { return *ptr_; }
    T* operator->() const noexcept { return ptr_; }
    explicit operator bool() const noexcept { return ptr_ != nullptr; }

private:
    T* ptr_ = nullptr;
    ControlBlock* control_ = nullptr;
};

template <class T>
void swap(SharedPtr<T>& left, SharedPtr<T>& right) noexcept {
    left.swap(right);
}

} // namespace lab5
