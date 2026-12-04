#pragma once

struct _EXCEPTION_POINTERS;

namespace aw {

class CrashHandler {
public:
    CrashHandler();
    virtual ~CrashHandler();

    static void Init(CrashHandler* handler);

protected:
    virtual long OnException(_EXCEPTION_POINTERS* ex) = 0;
    static long __stdcall UnhandledException(_EXCEPTION_POINTERS* ex);

    void* m_vehHandle = nullptr;
    static inline CrashHandler* s_crashHandler = nullptr;
};

class CrashHandlerPublic : public CrashHandler {
public:
    CrashHandlerPublic() = default;

protected:
    long OnException(_EXCEPTION_POINTERS* ex) override;

private:
    bool m_handlingCrash = false;
};

} // namespace aw
