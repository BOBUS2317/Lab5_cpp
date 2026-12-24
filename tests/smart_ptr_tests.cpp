#include "shared_ptr.hpp"
#include "unique_ptr.hpp"

#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

using lab5::SharedPtr;
using lab5::UniquePtr;

static_assert(!std::is_copy_constructible_v<UniquePtr<int>>);
static_assert(!std::is_copy_assignable_v<UniquePtr<int>>);
static_assert(std::is_nothrow_move_constructible_v<UniquePtr<int>>);
static_assert(std::is_nothrow_move_assignable_v<UniquePtr<int>>);
static_assert(std::is_nothrow_copy_constructible_v<SharedPtr<int>>);
static_assert(std::is_nothrow_move_constructible_v<SharedPtr<int>>);
static_assert(!std::is_convertible_v<UniquePtr<int>, bool>);
static_assert(!std::is_convertible_v<SharedPtr<int>, bool>);

void check(bool condition) {
    if (!condition) {
        throw std::runtime_error("Test condition failed");
    }
}

struct Tracked {
    int* destroyed;
    int value;
    explicit Tracked(int& counter, int v = 7) : destroyed(&counter), value(v) {}
    ~Tracked() {
        ++*destroyed;
    }
};

struct CountingDelete {
    int* calls;
    void operator()(Tracked* ptr) const noexcept {
        ++*calls;
        delete ptr;
    }
};

// Удалитель со счётчиком, который можно перемещать, но нельзя копировать.
struct MoveOnlyDelete {
    int* calls;
    explicit MoveOnlyDelete(int& counter) noexcept : calls(&counter) {}
    MoveOnlyDelete(const MoveOnlyDelete&) = delete;
    MoveOnlyDelete& operator=(const MoveOnlyDelete&) = delete;
    MoveOnlyDelete(MoveOnlyDelete&&) noexcept = default;
    MoveOnlyDelete& operator=(MoveOnlyDelete&&) noexcept = default;
    void operator()(Tracked* ptr) const noexcept {
        ++*calls;
        delete ptr;
    }
};

void unique_empty() {
    UniquePtr<int> ptr;
    check(!ptr);
    check(ptr.get() == nullptr);
    check(ptr.release() == nullptr);
    ptr.reset();
    ptr.swap(ptr);
    UniquePtr<int> explicit_null(nullptr);
    check(!explicit_null);
}
void unique_access() {
    int destroyed = 0;
    {
        auto* raw = new Tracked(destroyed);
        const UniquePtr<Tracked> ptr(raw);
        check(ptr.get() != nullptr);
        check(ptr.get() == raw);
        check(&*ptr == raw);
        check(ptr->value == 7);
        (*ptr).value = 42;
        check(raw->value == 42);
        check(destroyed == 0);
    }
    check(destroyed == 1);
}
void unique_move_construct() {
    int destroyed = 0;
    {
        UniquePtr<Tracked> source(new Tracked(destroyed));
        auto* raw = source.get();
        UniquePtr<Tracked> target(std::move(source));
        check(!source);
        check(target.get() == raw);
        check(destroyed == 0);
    }
    check(destroyed == 1);
}
void unique_move_assign() {
    int destroyed = 0;
    {
        UniquePtr<Tracked> source(new Tracked(destroyed));
        UniquePtr<Tracked> target(new Tracked(destroyed));
        auto* raw = source.get();
        target = std::move(source);
        check(!source);
        check(target.get() == raw);
        check(destroyed == 1);
    }
    check(destroyed == 2);
}
void unique_move_empty_and_self() {
    int destroyed = 0;
    UniquePtr<Tracked> ptr(new Tracked(destroyed));
    auto* alias = &ptr;
    ptr = std::move(*alias);
    check(ptr.get() != nullptr);
    check(destroyed == 0);
    UniquePtr<Tracked> empty;
    ptr = std::move(empty);
    check(!ptr);
    check(!empty);
    check(destroyed == 1);
    UniquePtr<Tracked> moved(std::move(empty));
    check(!moved);
}
void unique_release() {
    int destroyed = 0;
    Tracked* raw;
    {
        UniquePtr<Tracked> ptr(new Tracked(destroyed));
        raw = ptr.release();
        check(raw != nullptr);
        check(!ptr);
        check(destroyed == 0);
    }
    check(destroyed == 0);
    delete raw;
    check(destroyed == 1);
}
void unique_reset() {
    int destroyed = 0;
    UniquePtr<Tracked> ptr(new Tracked(destroyed));
    ptr.reset(new Tracked(destroyed, 99));
    check(destroyed == 1);
    check(ptr->value == 99);
    ptr.reset(ptr.get());
    check(destroyed == 1);
    check(ptr->value == 99);
    ptr.reset();
    check(!ptr);
    check(destroyed == 2);
    ptr.reset();
    check(destroyed == 2);
}
void unique_swap() {
    UniquePtr<int> a(new int(1)), b(new int(2));
    int* first = a.get();
    int* second = b.get();
    a.swap(b);
    check(a.get() == second);
    check(b.get() == first);
    UniquePtr<int> empty;
    using std::swap;
    swap(a, empty);
    check(!a);
    check(empty.get() == second);
}
void unique_custom_delete() {
    int destroyed = 0, calls = 0;
    {
        UniquePtr<Tracked, CountingDelete> ptr(new Tracked(destroyed), {&calls});
        ptr.reset(new Tracked(destroyed));
        check(calls == 1);
    }
    check(calls == 2);
    check(destroyed == 2);
}
void unique_deleter_move() {
    int destroyed = 0, first = 0, second = 0;
    {
        UniquePtr<Tracked, MoveOnlyDelete> a(new Tracked(destroyed), MoveOnlyDelete(first));
        UniquePtr<Tracked, MoveOnlyDelete> b(new Tracked(destroyed), MoveOnlyDelete(second));
        UniquePtr<Tracked, MoveOnlyDelete> c(std::move(a));
        check(!a);
        b = std::move(c);
        check(!c);
        check(second == 1);
        check(first == 0);
    }
    check(first == 1);
    check(second == 1);
    check(destroyed == 2);
}
void unique_deleter_swap() {
    int destroyed = 0, first = 0, second = 0;
    {
        UniquePtr<Tracked, CountingDelete> a(new Tracked(destroyed), {&first});
        UniquePtr<Tracked, CountingDelete> b(new Tracked(destroyed), {&second});
        a.swap(b);
        a.reset();
        check(second == 1);
        check(first == 0);
    }
    check(second == 1);
    check(first == 1);
    check(destroyed == 2);
}
void delete_int(int* ptr) {
    delete ptr;
}

void unique_function_delete() {
    UniquePtr<int, void (*)(int*)> ptr(new int(42), delete_int);
    check(*ptr == 42);
}
void unique_file_delete() {
    int calls = 0;
    struct CloseFile {
        int* calls;
        void operator()(std::FILE* file) const noexcept {
            ++*calls;
            std::fclose(file);
        }
    };
    {
        std::FILE* raw = nullptr;
#ifdef _MSC_VER
        check(fopen_s(&raw, "lab5-file-test.tmp", "w+b") == 0);
#else
        raw = std::fopen("lab5-file-test.tmp", "w+b");
#endif
        UniquePtr<std::FILE, CloseFile> file(raw, {&calls});
        check(file.get() != nullptr);
        check(std::fputs("RAII", file.get()) >= 0);
    }
    check(calls == 1);
    check(std::remove("lab5-file-test.tmp") == 0);
}
void unique_exception() {
    int destroyed = 0, calls = 0;
    try {
        UniquePtr<Tracked, CountingDelete> ptr(new Tracked(destroyed), {&calls});
        throw std::runtime_error("expected");
    } catch (const std::runtime_error&) {
        // В этом тесте исключение ожидается.
    }
    check(calls == 1);
    check(destroyed == 1);
}
void shared_empty() {
    SharedPtr<int> ptr;
    check(!ptr);
    check(ptr.get() == nullptr);
    check(ptr.use_count() == 0);
    SharedPtr<int> null(nullptr);
    check(!null);
    check(null.use_count() == 0);
    SharedPtr<int> copy(ptr);
    check(copy.use_count() == 0);
    SharedPtr<int> moved(std::move(copy));
    check(!moved);
    check(!copy);
    ptr.reset();
    ptr.swap(ptr);
}
void shared_access() {
    int destroyed = 0;
    {
        auto* raw = new Tracked(destroyed);
        const SharedPtr<Tracked> ptr(raw);
        check(ptr.get() != nullptr);
        check(ptr.get() == raw);
        check(&*ptr == raw);
        check(ptr.use_count() == 1);
        check(ptr->value == 7);
        (*ptr).value = 99;
        check(raw->value == 99);
    }
    check(destroyed == 1);
}
void shared_copy_and_last_owner() {
    int destroyed = 0;
    SharedPtr<Tracked> last;
    {
        SharedPtr<Tracked> first(new Tracked(destroyed));
        {
            SharedPtr<Tracked> second(first);
            check(second.get() == first.get());
            check(first.use_count() == 2);
            last = second;
            check(first.use_count() == 3);
        }
        check(first.use_count() == 2);
        check(destroyed == 0);
    }
    check(last.use_count() == 1);
    check(destroyed == 0);
    last.reset();
    check(destroyed == 1);
    check(last.use_count() == 0);
}
void shared_copy_assign_replaces() {
    int old = 0, current = 0;
    {
        SharedPtr<Tracked> a(new Tracked(old)), b(new Tracked(current));
        a = b;
        check(old == 1);
        check(current == 0);
        check(a.get() == b.get());
        check(b.use_count() == 2);
    }
    check(old == 1);
    check(current == 1);
}
void shared_move_construct() {
    SharedPtr<int> source(new int(42));
    auto copy = source;
    auto* raw = source.get();
    SharedPtr<int> target(std::move(source));
    check(!source);
    check(source.use_count() == 0);
    check(target.get() == raw);
    check(target.use_count() == 2);
    check(copy.use_count() == 2);
}
void shared_move_assign_replaces() {
    int old = 0, current = 0;
    {
        SharedPtr<Tracked> a(new Tracked(old)), b(new Tracked(current));
        auto copy = b;
        a = std::move(b);
        check(!b);
        check(b.use_count() == 0);
        check(old == 1);
        check(a.get() == copy.get());
        check(a.use_count() == 2);
    }
    check(current == 1);
}
void shared_assign_same_group() {
    SharedPtr<int> a(new int(42));
    auto b = a;
    a = b;
    check(a.use_count() == 2);
    a = std::move(b);
    check(!b);
    check(a.use_count() == 1);
    check(*a == 42);
}
void shared_self_assignment() {
    SharedPtr<int> a(new int(42));
    SharedPtr<int> b = a;
    SharedPtr<int>* alias = &a;
    auto* raw = a.get();
    a = *alias;
    check(a.get() == raw);
    check(a.use_count() == 2);
    a = std::move(*alias);
    check(a.get() == raw);
    check(b.use_count() == 2);
    SharedPtr<int> empty;
    SharedPtr<int>* empty_alias = &empty;
    empty = *empty_alias;
    empty = std::move(*empty_alias);
    check(!empty);
}
void shared_assign_empty() {
    int destroyed = 0;
    SharedPtr<Tracked> a(new Tracked(destroyed)), empty;
    a = empty;
    check(!a);
    check(destroyed == 1);
    a = SharedPtr<Tracked>(new Tracked(destroyed));
    a = std::move(empty);
    check(!a);
    check(destroyed == 2);
}
void shared_reset() {
    int destroyed = 0;
    SharedPtr<Tracked> a(new Tracked(destroyed));
    auto b = a;
    a.reset();
    check(!a);
    check(a.use_count() == 0);
    check(b.use_count() == 1);
    check(destroyed == 0);
    b.reset();
    check(destroyed == 1);
    b.reset();
    check(destroyed == 1);
}
void shared_swap() {
    SharedPtr<int> a(new int(1)), b(new int(2));
    auto copy = a;
    int* first = a.get();
    int* second = b.get();
    a.swap(b);
    check(a.get() == second);
    check(a.use_count() == 1);
    check(b.get() == first);
    check(b.use_count() == 2);
    check(copy.use_count() == 2);
    SharedPtr<int> empty;
    using std::swap;
    swap(b, empty);
    check(!b);
    check(empty.use_count() == 2);
}
void shared_exception() {
    int destroyed = 0;
    SharedPtr<Tracked> survivor;
    try {
        SharedPtr<Tracked> local(new Tracked(destroyed));
        survivor = local;
        throw std::runtime_error("expected");
    } catch (const std::runtime_error&) {
        // В этом тесте исключение ожидается.
    }
    check(destroyed == 0);
    check(survivor.use_count() == 1);
    survivor.reset();
    check(destroyed == 1);
    try {
        SharedPtr<Tracked> local(new Tracked(destroyed));
        auto copy = local;
        throw std::runtime_error("expected");
    } catch (const std::runtime_error&) {
        // В этом тесте исключение ожидается.
    }
    check(destroyed == 2);
}

int run_test(void (*test)(), const char* name) {
    try {
        test();
        std::cout << "[PASS] " << name << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << name << ": " << error.what() << '\n';
        return 1;
    }
}

int main() {
    int failed = 0;
    failed += run_test(unique_empty, "unique_empty");
    failed += run_test(unique_access, "unique_access");
    failed += run_test(unique_move_construct, "unique_move_construct");
    failed += run_test(unique_move_assign, "unique_move_assign");
    failed += run_test(unique_move_empty_and_self, "unique_move_empty_and_self");
    failed += run_test(unique_release, "unique_release");
    failed += run_test(unique_reset, "unique_reset");
    failed += run_test(unique_swap, "unique_swap");
    failed += run_test(unique_custom_delete, "unique_custom_delete");
    failed += run_test(unique_deleter_move, "unique_deleter_move");
    failed += run_test(unique_deleter_swap, "unique_deleter_swap");
    failed += run_test(unique_function_delete, "unique_function_delete");
    failed += run_test(unique_file_delete, "unique_file_delete");
    failed += run_test(unique_exception, "unique_exception");
    failed += run_test(shared_empty, "shared_empty");
    failed += run_test(shared_access, "shared_access");
    failed += run_test(shared_copy_and_last_owner, "shared_copy_and_last_owner");
    failed += run_test(shared_copy_assign_replaces, "shared_copy_assign_replaces");
    failed += run_test(shared_move_construct, "shared_move_construct");
    failed += run_test(shared_move_assign_replaces, "shared_move_assign_replaces");
    failed += run_test(shared_assign_same_group, "shared_assign_same_group");
    failed += run_test(shared_self_assignment, "shared_self_assignment");
    failed += run_test(shared_assign_empty, "shared_assign_empty");
    failed += run_test(shared_reset, "shared_reset");
    failed += run_test(shared_swap, "shared_swap");
    failed += run_test(shared_exception, "shared_exception");
    std::cout << "26 tests, " << failed << " failures\n";
    if (failed != 0) {
        return 1;
    }
    return 0;
}
