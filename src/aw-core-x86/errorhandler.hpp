#pragma once

#include <string>
#include "../aw-crt-x86/crtinit.hpp"

struct _CONTEXT;
struct _EXCEPTION_POINTERS;
struct _EXCEPTION_RECORD;

namespace aw {

void ErrorHandler(const char* message);
void ErrorHandlerFinish();

std::string GetMemoryAddressInfo(void* address, bool* outValid = nullptr, void* processHandle = reinterpret_cast<void*>(-1));
std::string GetContextRegisters(_CONTEXT* ctx);
std::string GetCallStack(void** sp, void* stackLimit, void* stackBase, void* processHandle, int maxFrames);
std::string GetExceptionInfo(_EXCEPTION_POINTERS* ex);
std::string GetExceptionInfo(_EXCEPTION_RECORD* record, _CONTEXT* ctx, void* stackLimit, void* stackBase, void* processHandle);

} // namespace aw
