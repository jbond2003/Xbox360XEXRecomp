#pragma once
#include <cstddef>
#include <functional>

// Host stacks a thread switches between by hand: a title that keeps threads of its own on copied stacks (script
// threads that wait by longjmp) cannot return into the middle of a recompiled function, so each such thread of the
// title runs on a stack here and waits by leaving it.
namespace fiber {

struct Fiber;

// a stack that will run fn; every byte is committed, recompiled code makes no stack probes
Fiber* Create(std::function<void()> fn, size_t stack_bytes);
// frees a fiber that is not running: finished, or left waiting for good
void Destroy(Fiber* f);
// switches to the fiber, to its start or to where it left; back here when it leaves (false) or fn returned (true)
bool Run(Fiber* f);
// from inside a fiber: back to the Run that switched to it, and on from here at the next Run
void Leave();
// the fiber this code runs on, null on a thread's own stack
Fiber* Current();

}  // namespace fiber
