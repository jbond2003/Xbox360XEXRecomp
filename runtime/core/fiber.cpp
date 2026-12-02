#include "core/fiber.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/mman.h>
#include <ucontext.h>
#endif

namespace fiber {

struct Fiber {
    std::function<void()> fn;
    Fiber* outer = nullptr;  // the fiber that ran this one, null for the thread's own stack
    bool done = false;
#ifdef _WIN32
    void* handle = nullptr;
    void* from = nullptr;  // the fiber handle Run was called on
#else
    ucontext_t context{};
    ucontext_t from{};
    void* stack = nullptr;
    size_t stack_bytes = 0;
#endif
};

namespace {

thread_local Fiber* t_current = nullptr;

#ifdef _WIN32
thread_local void* t_thread = nullptr;  // the thread's own stack as a fiber

void CALLBACK Entry(void* arg) {
    Fiber* f = static_cast<Fiber*>(arg);
    f->fn();
    f->done = true;
    SwitchToFiber(f->from);
}
#else
thread_local Fiber* t_starting = nullptr;

void Entry() {
    Fiber* f = t_starting;
    f->fn();
    f->done = true;
    swapcontext(&f->context, &f->from);
}
#endif

}  // namespace

Fiber* Create(std::function<void()> fn, size_t stack_bytes) {
    Fiber* f = new Fiber;
    f->fn = std::move(fn);
#ifdef _WIN32
    f->handle = CreateFiberEx(stack_bytes, stack_bytes, 0, Entry, f);
    if (!f->handle) {
        delete f;
        return nullptr;
    }
#else
    void* stack = mmap(nullptr, stack_bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (stack == MAP_FAILED) {
        delete f;
        return nullptr;
    }
    f->stack = stack;
    f->stack_bytes = stack_bytes;
    getcontext(&f->context);
    f->context.uc_stack.ss_sp = stack;
    f->context.uc_stack.ss_size = stack_bytes;
    f->context.uc_link = nullptr;
    makecontext(&f->context, Entry, 0);
#endif
    return f;
}

void Destroy(Fiber* f) {
    if (!f) return;
#ifdef _WIN32
    DeleteFiber(f->handle);
#else
    munmap(f->stack, f->stack_bytes);
#endif
    delete f;
}

bool Run(Fiber* f) {
    f->outer = t_current;
    t_current = f;
#ifdef _WIN32
    if (!t_thread && !f->outer) {
        t_thread = IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiberEx(nullptr, 0);
    }
    f->from = GetCurrentFiber();
    SwitchToFiber(f->handle);
#else
    t_starting = f;
    swapcontext(&f->from, &f->context);
#endif
    t_current = f->outer;
    return f->done;
}

void Leave() {
    Fiber* f = t_current;
#ifdef _WIN32
    SwitchToFiber(f->from);
#else
    swapcontext(&f->context, &f->from);
#endif
}

Fiber* Current() { return t_current; }

}  // namespace fiber
