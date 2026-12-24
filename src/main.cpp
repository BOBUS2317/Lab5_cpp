#include "shared_ptr.hpp"
#include "unique_ptr.hpp"

#include <iostream>
#include <stdexcept>
#include <utility>

struct Resource {
    int value;
    explicit Resource(int v) : value(v) {
        std::cout << "Resource(" << value << ") created\n";
    }
    ~Resource() {
        std::cout << "Resource(" << value << ") destroyed\n";
    }
};

struct LoggingDelete {
    void operator()(Resource* ptr) const noexcept {
        std::cout << "Custom deleter\n";
        delete ptr;
    }
};

int main() {
    std::cout << "=== Unique ownership ===\n";
    {
        lab5::UniquePtr<Resource> first(new Resource(10));
        lab5::UniquePtr<Resource> second(std::move(first));
        std::cout << "Source empty: " << std::boolalpha << !first
                  << "; value: " << second->value << '\n';
        second.reset(new Resource(20));
    }
    std::cout << "=== Shared ownership ===\n";
    {
        lab5::SharedPtr<Resource> first(new Resource(30));
        lab5::SharedPtr<Resource> second(first);
        lab5::SharedPtr<Resource> third(std::move(second));
        std::cout << "Owners after copy and move: " << first.use_count() << '\n';
        first.reset();
        std::cout << "Owners after reset: " << third.use_count() << '\n';
    }
    std::cout << "=== Exception and custom deleter ===\n";
    try {
        lab5::UniquePtr<Resource, LoggingDelete> ptr(new Resource(40));
        throw std::runtime_error("demonstration exception");
    } catch (const std::exception& error) {
        std::cout << "Caught: " << error.what() << '\n';
    }
    return 0;
}
