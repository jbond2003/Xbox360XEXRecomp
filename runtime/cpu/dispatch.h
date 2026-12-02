#pragma once
#include <cstdint>
#include <filesystem>
#include <string>

#include "cpu/ppc_context.h"

// The recompiled code's tables: a function for each code word, the host side of each import, and guest addresses for
// host functions the guest calls through a pointer.
namespace dispatch {

#ifdef _WIN32
bool Load(const std::filesystem::path& dll);  // the game code DLL
#endif
void Init();  // after the kernel and XAM exports registered
uint32_t EntryPoint();
bool InCode(uint32_t va);
PPCFunc* Find(uint32_t guest);
PPCFunc* Body(uint32_t index);  // a recompiled body by its place in the DLL's PPCBodies
uint32_t Symbol(uint32_t index);  // a config symbol's address by its place in the DLL's PPCSymbols
PPCFunc* const* Table();  // for PPCContext::table
PPCFunc* const* Imports();  // for PPCContext::imports
uint32_t HostThunk(PPCFunc* fn);

// The code of a module the title loads beside its executable (XexLoadImage), built from a config with [xex] module =
// true and named after it. It comes from a library next to the executable: <exe>.<name>.dll, or the one library
// SetModuleLibrary names for every module, <exe>.<library>.dll.
struct Module {
    uint32_t image_base = 0;
    uint32_t entry = 0;
};
void SetModuleLibrary(const std::string& name);  // before the title loads a module
// loads the library once and binds its imports; null when there is none or it is not a module's
const Module* LoadModule(const std::string& name);
// whether calls into the module's code range reach its functions: on while the title has it loaded
void EnableModule(const Module* module, bool on);

// A title that switches stacks itself (script threads that wait by longjmp) is switched back inside the call it made
// to leave, a call its code never returns from. Called there, the next body that runs off its end behind that call
// returns to its caller instead of trapping.
void CameBack();

// [xex] releases: the loaded image's XDK layout values by key, which image_symbols.h's XDK_ names read
constexpr uint32_t kMaxLayoutKeys = 256;
extern uint32_t g_layout[kMaxLayoutKeys];
inline const uint32_t& Layout(uint32_t index) { return g_layout[index]; }

}  // namespace dispatch
