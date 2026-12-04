#include <windows.h>

namespace devldr {

// 0x40C360 and 0x40C940 release the two owned buffer pointers in order.
void ReleaseHeapBuffers(void* firstBuffer, void* secondBuffer) {
    if (firstBuffer)
        HeapFree(GetProcessHeap(), 0, firstBuffer);
    if (secondBuffer)
        HeapFree(GetProcessHeap(), 0, secondBuffer);
}

} // namespace devldr
