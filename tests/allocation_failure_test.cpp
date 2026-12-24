#include "shared_ptr.hpp"

#include <cstdlib>
#include <iostream>
#include <new>

// Только для этого теста: следующий new завершится исключением.
static bool fail_next = false;

void* operator new(std::size_t size) {
    if (fail_next) {
        fail_next = false;
        throw std::bad_alloc();
    }
    if (size == 0) {
        size = 1;
    }
    void* memory = std::malloc(size);
    if (memory == nullptr) {
        throw std::bad_alloc();
    }
    return memory;
}
void operator delete(void* ptr) noexcept {
    std::free(ptr);
}
void operator delete(void* ptr, std::size_t) noexcept {
    std::free(ptr);
}

struct Tracked {
    int* counter;
    ~Tracked() {
        ++*counter;
    }
};

int main() {
    int destroyed = 0;
    Tracked* raw = new Tracked{&destroyed};
    fail_next = true; // Следующий new создаёт управляющий блок SharedPtr.
    bool caught = false;
    try {
        lab5::SharedPtr<Tracked> ptr(raw);
    } catch (const std::bad_alloc&) {
        caught = true;
    }
    fail_next = false;
    if (!caught || destroyed != 1) {
        std::cerr << "[FAIL] control block allocation failure: destroyed=" << destroyed << '\n';
        return 1;
    }
    std::cout << "[PASS] control block allocation failure: resource deleted exactly once\n";
    return 0;
}
