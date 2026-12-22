#include "shared_ptr.hpp"
#include "unique_ptr.hpp"

#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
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

#define CHECK(expression) do { if (!(expression)) { \
    throw std::runtime_error(std::string(__FILE__) + ":" + std::to_string(__LINE__) \
        + ": " #expression); } } while (false)

struct Tracked {
    int* destroyed;
    int value;
    explicit Tracked(int& counter, int v = 7) : destroyed(&counter), value(v) {}
    ~Tracked() { ++*destroyed; }
};

struct CountingDelete {
    int* calls;
    void operator()(Tracked* ptr) const noexcept { ++*calls; delete ptr; }
};

// Move-only, stateful deleter: moving an owner must also move this state.
struct MoveOnlyDelete {
    int* calls;
    explicit MoveOnlyDelete(int& counter) noexcept : calls(&counter) {}
    MoveOnlyDelete(const MoveOnlyDelete&) = delete;
    MoveOnlyDelete& operator=(const MoveOnlyDelete&) = delete;
    MoveOnlyDelete(MoveOnlyDelete&&) noexcept = default;
    MoveOnlyDelete& operator=(MoveOnlyDelete&&) noexcept = default;
    void operator()(Tracked* ptr) const noexcept { ++*calls; delete ptr; }
};

void unique_empty() {
    UniquePtr<int> ptr;
    CHECK(!ptr); CHECK(ptr.get() == nullptr); CHECK(ptr.release() == nullptr);
    ptr.reset(); ptr.swap(ptr);
    UniquePtr<int> explicit_null(nullptr);
    CHECK(!explicit_null);
}
void unique_access() {
    int destroyed = 0;
    {
        auto* raw = new Tracked(destroyed);
        const UniquePtr<Tracked> ptr(raw);
        CHECK(ptr); CHECK(ptr.get() == raw); CHECK(&*ptr == raw);
        CHECK(ptr->value == 7); (*ptr).value = 42; CHECK(raw->value == 42);
        CHECK(destroyed == 0);
    }
    CHECK(destroyed == 1);
}
void unique_move_construct() {
    int destroyed = 0;
    {
        UniquePtr<Tracked> source(new Tracked(destroyed));
        auto* raw = source.get();
        UniquePtr<Tracked> target(std::move(source));
        CHECK(!source); CHECK(target.get() == raw); CHECK(destroyed == 0);
    }
    CHECK(destroyed == 1);
}
void unique_move_assign() {
    int destroyed = 0;
    {
        UniquePtr<Tracked> source(new Tracked(destroyed));
        UniquePtr<Tracked> target(new Tracked(destroyed));
        auto* raw = source.get();
        target = std::move(source);
        CHECK(!source); CHECK(target.get() == raw); CHECK(destroyed == 1);
    }
    CHECK(destroyed == 2);
}
void unique_move_empty_and_self() {
    int destroyed = 0;
    UniquePtr<Tracked> ptr(new Tracked(destroyed));
    auto* alias = &ptr;
    ptr = std::move(*alias);
    CHECK(ptr); CHECK(destroyed == 0);
    UniquePtr<Tracked> empty;
    ptr = std::move(empty);
    CHECK(!ptr); CHECK(!empty); CHECK(destroyed == 1);
    UniquePtr<Tracked> moved(std::move(empty));
    CHECK(!moved);
}
void unique_release() {
    int destroyed = 0;
    Tracked* raw;
    {
        UniquePtr<Tracked> ptr(new Tracked(destroyed));
        raw = ptr.release();
        CHECK(raw != nullptr); CHECK(!ptr); CHECK(destroyed == 0);
    }
    CHECK(destroyed == 0);
    delete raw;
    CHECK(destroyed == 1);
}
void unique_reset() {
    int destroyed = 0;
    UniquePtr<Tracked> ptr(new Tracked(destroyed));
    ptr.reset(new Tracked(destroyed, 99));
    CHECK(destroyed == 1); CHECK(ptr->value == 99);
    ptr.reset(ptr.get()); CHECK(destroyed == 1); CHECK(ptr->value == 99);
    ptr.reset(); CHECK(!ptr); CHECK(destroyed == 2);
    ptr.reset(); CHECK(destroyed == 2);
}
void unique_swap() {
    UniquePtr<int> a(new int(1)), b(new int(2));
    auto* first = a.get(); auto* second = b.get();
    a.swap(b); CHECK(a.get() == second); CHECK(b.get() == first);
    UniquePtr<int> empty;
    using std::swap;
    swap(a, empty); CHECK(!a); CHECK(empty.get() == second);
}
void unique_custom_delete() {
    int destroyed = 0, calls = 0;
    {
        UniquePtr<Tracked, CountingDelete> ptr(new Tracked(destroyed), {&calls});
        ptr.reset(new Tracked(destroyed)); CHECK(calls == 1);
    }
    CHECK(calls == 2); CHECK(destroyed == 2);
}
void unique_deleter_move() {
    int destroyed = 0, first = 0, second = 0;
    {
        UniquePtr<Tracked, MoveOnlyDelete> a(new Tracked(destroyed), MoveOnlyDelete(first));
        UniquePtr<Tracked, MoveOnlyDelete> b(new Tracked(destroyed), MoveOnlyDelete(second));
        UniquePtr<Tracked, MoveOnlyDelete> c(std::move(a));
        CHECK(!a);
        b = std::move(c);
        CHECK(!c); CHECK(second == 1); CHECK(first == 0);
    }
    CHECK(first == 1); CHECK(second == 1); CHECK(destroyed == 2);
}
void unique_deleter_swap() {
    int destroyed = 0, first = 0, second = 0;
    {
        UniquePtr<Tracked, CountingDelete> a(new Tracked(destroyed), {&first});
        UniquePtr<Tracked, CountingDelete> b(new Tracked(destroyed), {&second});
        a.swap(b); a.reset();
        CHECK(second == 1); CHECK(first == 0);
    }
    CHECK(second == 1); CHECK(first == 1); CHECK(destroyed == 2);
}
void unique_function_delete() {
    UniquePtr<int, void (*)(int*)> ptr(new int(42), +[](int* p) { delete p; });
    CHECK(*ptr == 42);
}
void unique_file_delete() {
    int calls = 0;
    struct CloseFile {
        int* calls;
        void operator()(std::FILE* file) const noexcept { ++*calls; std::fclose(file); }
    };
    {
        std::FILE* raw = nullptr;
#ifdef _MSC_VER
        CHECK(fopen_s(&raw, "lab5-file-test.tmp", "w+b") == 0);
#else
        raw = std::fopen("lab5-file-test.tmp", "w+b");
#endif
        UniquePtr<std::FILE, CloseFile> file(raw, {&calls});
        CHECK(file);
        CHECK(std::fputs("RAII", file.get()) >= 0);
    }
    CHECK(calls == 1);
    CHECK(std::remove("lab5-file-test.tmp") == 0);
}
void unique_exception() {
    int destroyed = 0, calls = 0;
    try {
        UniquePtr<Tracked, CountingDelete> ptr(new Tracked(destroyed), {&calls});
        throw std::runtime_error("expected");
    } catch (const std::runtime_error&) {}
    CHECK(calls == 1); CHECK(destroyed == 1);
}
void shared_empty() {
    SharedPtr<int> ptr;
    CHECK(!ptr); CHECK(ptr.get() == nullptr); CHECK(ptr.use_count() == 0);
    SharedPtr<int> null(nullptr); CHECK(!null); CHECK(null.use_count() == 0);
    SharedPtr<int> copy(ptr); CHECK(copy.use_count() == 0);
    SharedPtr<int> moved(std::move(copy)); CHECK(!moved); CHECK(!copy);
    ptr.reset(); ptr.swap(ptr);
}
void shared_access() {
    int destroyed = 0;
    {
        auto* raw = new Tracked(destroyed);
        const SharedPtr<Tracked> ptr(raw);
        CHECK(ptr); CHECK(ptr.get() == raw); CHECK(&*ptr == raw);
        CHECK(ptr.use_count() == 1); CHECK(ptr->value == 7);
        (*ptr).value = 99; CHECK(raw->value == 99);
    }
    CHECK(destroyed == 1);
}
void shared_copy_and_last_owner() {
    int destroyed = 0;
    SharedPtr<Tracked> last;
    {
        SharedPtr<Tracked> first(new Tracked(destroyed));
        {
            SharedPtr<Tracked> second(first);
            CHECK(second.get() == first.get()); CHECK(first.use_count() == 2);
            last = second; CHECK(first.use_count() == 3);
        }
        CHECK(first.use_count() == 2); CHECK(destroyed == 0);
    }
    CHECK(last.use_count() == 1); CHECK(destroyed == 0);
    last.reset(); CHECK(destroyed == 1); CHECK(last.use_count() == 0);
}
void shared_copy_assign_replaces() {
    int old = 0, current = 0;
    {
        SharedPtr<Tracked> a(new Tracked(old)), b(new Tracked(current));
        a = b;
        CHECK(old == 1); CHECK(current == 0);
        CHECK(a.get() == b.get()); CHECK(b.use_count() == 2);
    }
    CHECK(old == 1); CHECK(current == 1);
}
void shared_move_construct() {
    SharedPtr<int> source(new int(42)); auto copy = source;
    auto* raw = source.get();
    SharedPtr<int> target(std::move(source));
    CHECK(!source); CHECK(source.use_count() == 0);
    CHECK(target.get() == raw); CHECK(target.use_count() == 2); CHECK(copy.use_count() == 2);
}
void shared_move_assign_replaces() {
    int old = 0, current = 0;
    {
        SharedPtr<Tracked> a(new Tracked(old)), b(new Tracked(current));
        auto copy = b;
        a = std::move(b);
        CHECK(!b); CHECK(b.use_count() == 0); CHECK(old == 1);
        CHECK(a.get() == copy.get()); CHECK(a.use_count() == 2);
    }
    CHECK(current == 1);
}
void shared_assign_same_group() {
    SharedPtr<int> a(new int(42)); auto b = a;
    a = b; CHECK(a.use_count() == 2);
    a = std::move(b);
    CHECK(!b); CHECK(a.use_count() == 1); CHECK(*a == 42);
}
void shared_self_assignment() {
    SharedPtr<int> a(new int(42)); auto b = a; auto* alias = &a;
    auto* raw = a.get();
    a = *alias; CHECK(a.get() == raw); CHECK(a.use_count() == 2);
    a = std::move(*alias); CHECK(a.get() == raw); CHECK(b.use_count() == 2);
    SharedPtr<int> empty; auto* empty_alias = &empty;
    empty = *empty_alias; empty = std::move(*empty_alias); CHECK(!empty);
}
void shared_assign_empty() {
    int destroyed = 0;
    SharedPtr<Tracked> a(new Tracked(destroyed)), empty;
    a = empty; CHECK(!a); CHECK(destroyed == 1);
    a = SharedPtr<Tracked>(new Tracked(destroyed));
    a = std::move(empty); CHECK(!a); CHECK(destroyed == 2);
}
void shared_reset() {
    int destroyed = 0;
    SharedPtr<Tracked> a(new Tracked(destroyed)); auto b = a;
    a.reset(); CHECK(!a); CHECK(a.use_count() == 0);
    CHECK(b.use_count() == 1); CHECK(destroyed == 0);
    b.reset(); CHECK(destroyed == 1);
    b.reset(); CHECK(destroyed == 1);
}
void shared_swap() {
    SharedPtr<int> a(new int(1)), b(new int(2)); auto copy = a;
    auto* first = a.get(); auto* second = b.get();
    a.swap(b);
    CHECK(a.get() == second); CHECK(a.use_count() == 1);
    CHECK(b.get() == first); CHECK(b.use_count() == 2); CHECK(copy.use_count() == 2);
    SharedPtr<int> empty;
    using std::swap;
    swap(b, empty); CHECK(!b); CHECK(empty.use_count() == 2);
}
void shared_exception() {
    int destroyed = 0;
    SharedPtr<Tracked> survivor;
    try {
        SharedPtr<Tracked> local(new Tracked(destroyed));
        survivor = local;
        throw std::runtime_error("expected");
    } catch (const std::runtime_error&) {}
    CHECK(destroyed == 0); CHECK(survivor.use_count() == 1);
    survivor.reset(); CHECK(destroyed == 1);
    try {
        SharedPtr<Tracked> local(new Tracked(destroyed)); auto copy = local;
        throw std::runtime_error("expected");
    } catch (const std::runtime_error&) {}
    CHECK(destroyed == 2);
}

int main() {
    struct Test { const char* name; void (*run)(); };
    const Test tests[] = {
#define TEST(name) {#name, name}
        TEST(unique_empty), TEST(unique_access), TEST(unique_move_construct),
        TEST(unique_move_assign), TEST(unique_move_empty_and_self), TEST(unique_release),
        TEST(unique_reset), TEST(unique_swap), TEST(unique_custom_delete),
        TEST(unique_deleter_move), TEST(unique_deleter_swap), TEST(unique_function_delete),
        TEST(unique_file_delete), TEST(unique_exception), TEST(shared_empty),
        TEST(shared_access), TEST(shared_copy_and_last_owner), TEST(shared_copy_assign_replaces),
        TEST(shared_move_construct), TEST(shared_move_assign_replaces),
        TEST(shared_assign_same_group), TEST(shared_self_assignment),
        TEST(shared_assign_empty), TEST(shared_reset), TEST(shared_swap), TEST(shared_exception)
#undef TEST
    };
    int failed = 0;
    for (const auto& test : tests) {
        try {
            test.run(); std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cerr << "[FAIL] " << test.name << ": " << error.what() << '\n';
        }
    }
    std::cout << std::size(tests) << " tests, " << failed << " failures\n";
    return failed == 0 ? 0 : 1;
}
