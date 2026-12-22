#include "shared_ptr.hpp"

#include <cstdlib>
#include <iostream>
#include <new>

// Isolated executable: inject one allocation failure without changing the library.
namespace {
bool fail_next = false;
}

void* operator new(std::size_t size) {
    if (fail_next) {
        fail_next = false;
        throw std::bad_alloc();
    }
    if (void* ptr = std::malloc(size == 0 ? 1 : size)) {
        return ptr;
    }
    throw std::bad_alloc();
}
void operator delete(void* ptr) noexcept { std::free(ptr); }
void operator delete(void* ptr, std::size_t) noexcept { std::free(ptr); }

int main() {
    int destroyed = 0;
    struct Tracked {
        int* counter;
        ~Tracked() { ++*counter; }
    };
    auto* raw = new Tracked{&destroyed};
    fail_next = true; // The next allocation is SharedPtr's control block.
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
}
