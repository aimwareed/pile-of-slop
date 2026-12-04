#include "crashhandler.hpp"
#include "errorhandler.hpp"
#include "perftimer.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace aw {

CrashHandler::CrashHandler() {
    m_vehHandle = AddVectoredExceptionHandler(0, &CrashHandler::UnhandledException);
}

CrashHandler::~CrashHandler() {
    RemoveVectoredExceptionHandler(m_vehHandle);
}

void CrashHandler::Init(CrashHandler* handler) {
    s_crashHandler = handler;
}

long __stdcall CrashHandler::UnhandledException(_EXCEPTION_POINTERS* ex) {
    if (ex->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION) {
        const auto addr = reinterpret_cast<uintptr_t>(ex->ExceptionRecord->ExceptionAddress);
        const auto isBadPtr = reinterpret_cast<uintptr_t>(&IsBadReadPtr);
        if (addr >= isBadPtr && addr <= (isBadPtr + 112 * sizeof(void*))) {
            return EXCEPTION_CONTINUE_SEARCH;
        }
    }
    if (!s_crashHandler) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    return s_crashHandler->OnException(ex);
}

long CrashHandlerPublic::OnException(_EXCEPTION_POINTERS* ex) {
    const DWORD code = ex->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_ACCESS_VIOLATION || code == STATUS_HEAP_CORRUPTION) {
        const CONTEXT* ctx = ex->ContextRecord;
        if (ctx->Eax || ctx->Ebx || ctx->Ecx || ctx->Edx ||
            ctx->Esi || ctx->Edi || ctx->Esp || ctx->Ebp ||
            (ctx->Eip && ex->ExceptionRecord->ExceptionAddress)) {
            while (m_handlingCrash) {
                Sleep(1000);
            }
            m_handlingCrash = true;

            std::string text = GetExceptionInfo(ex);
            text += "\nPost this information on our forums using CTRL+C.";

            PerfTimer timer;
            MessageBoxA(nullptr, text.c_str(), nullptr, MB_ICONERROR);
            if (timer.GetElapsedSeconds() < 1.0) {
                Sleep(10000);
            }
            ErrorHandlerFinish();
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

} // namespace aw
