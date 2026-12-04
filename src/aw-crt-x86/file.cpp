struct _iobuf;
namespace aw { void ErrorHandler(const char* message); }

extern "C" _iobuf* __cdecl __acrt_iob_func(unsigned int) {
    aw::ErrorHandler("Generic");
    return nullptr;
}
