// The shipped DLL accepts destructor registrations and discards them.
extern "C" int __cdecl atexit(void (__cdecl*)()) {
    return 0;
}
