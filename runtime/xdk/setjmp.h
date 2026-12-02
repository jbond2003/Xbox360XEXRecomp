#pragma once
#include <cstdint>

#include "cpu/ppc_context.h"

namespace xdk {

// A title that switches stacks by longjmp (xdk/setjmp.cpp): asked on each longjmp once the guest registers are the
// buffer's. True when the game took the jump as leaving a stack of its own and that stack has been switched back
// to: longjmp then returns to its caller, which goes on as the title would after its own switch back.
extern bool (*g_long_jump)(PPCContext& ctx, uint32_t buffer);

// lands in the host frame whose setjmp took the guest buffer last, the registers being what the guest longjmp left
[[noreturn]] void LongJumpHost(PPCContext& ctx, uint32_t buffer);

}  // namespace xdk
