// PE32 import data at the original image layout. The normal link uses the .def files.
// The IDB retains the lookup tables. The unbound address tables mirror their entries.
.set imports_rva, 0x2912fc
.set iat_rva,     0x1c3000

.section .pe_iat,"dr"
.Liat:
.section .pe_imp,"dr"
.Limports:

.macro descriptor module
    .long imports_rva + (.Llookup_\module - .Limports)
    .long 0, 0
    .long imports_rva + (.Lname_\module - .Limports)
    .long iat_rva + (.Laddr_\module - .Liat)
.endm

.macro begin_table module
    .section .pe_iat,"dr"
.Laddr_\module:
    .section .pe_imp,"dr"
.Llookup_\module:
.endm

.macro import symbol
    .section .pe_iat,"dr"
    .long imports_rva + (.Lhint_\symbol - .Limports)
    .section .pe_imp,"dr"
    .long imports_rva + (.Lhint_\symbol - .Limports)
.endm

.macro end_table
    .section .pe_iat,"dr"
    .long 0
    .section .pe_imp,"dr"
    .long 0
.endm

.macro hint symbol, value
.Lhint_\symbol:
    .short \value
    .asciz "\symbol"
    .balign 2, 0
.endm

.macro module_name module
.Lname_\module:
    .asciz "\module\().dll"
    .balign 2, 0
.endm

descriptor msvcrt
descriptor KERNEL32
descriptor USER32
descriptor GDI32
descriptor SHELL32
descriptor ntdll
.zero 20

begin_table GDI32
    import SetTextColor
    import RemoveFontMemResourceEx
    import CreateCompatibleDC
    import CreateFontA
    import DeleteDC
    import DeleteObject
    import GetGlyphOutlineW
    import GetTextExtentPoint32W
    import GetFontUnicodeRanges
    import SelectObject
    import SetBkColor
    import SetMapMode
    import SetTextAlign
    import CreateDIBSection
    import ExtTextOutW
    import AddFontMemResourceEx
end_table

begin_table KERNEL32
    import GlobalLock
    import GlobalUnlock
    import GlobalAlloc
    import IsBadReadPtr
    import RemoveVectoredExceptionHandler
    import AddVectoredExceptionHandler
    import RtlCaptureContext
    import CreateDirectoryW
    import QueryPerformanceCounter
    import GetProcAddress
    import EnterCriticalSection
    import LeaveCriticalSection
    import DeleteCriticalSection
    import WaitForSingleObject
    import GetModuleHandleExA
    import GlobalFree
    import CreateFileW
    import DeleteFileW
    import FindClose
    import GetCurrentProcessId
    import FindFirstFileW
    import FindNextFileW
    import GetFileSize
    import WriteFile
    import MoveFileW
    import RtlUnwind
    import SetLastError
    import GetLastError
    import GetTickCount64
    import Sleep
    import QueryPerformanceFrequency
    import FormatMessageA
    import ReadFile
    import CloseHandle
end_table

begin_table SHELL32
    import ShellExecuteW
end_table

begin_table USER32
    import GetCursorPos
    import SetWindowLongW
    import GetRawInputData
    import GetForegroundWindow
    import GetWindowLongW
    import ScreenToClient
    import EmptyClipboard
    import GetClipboardData
    import SetClipboardData
    import CloseClipboard
    import OpenClipboard
    import GetWindowThreadProcessId
    import MessageBoxA
    import IsIconic
    import GetWindowTextW
    import GetClientRect
    import EnumWindows
    import CallWindowProcW
    import IsClipboardFormatAvailable
    import GetClassNameW
end_table

begin_table msvcrt
    import _vsnprintf_s
    import _purecall
    import __libm_sse2_tanf
    import __libm_sse2_acosf
    import strtol
    import qsort
    import strrchr
    import strlen
    import __libm_sse2_pow
    import __p__fmode
    import _ftol2
    import ldexp
    import fmod
    import atan2
    import tanh
    import cosh
    import sinh
    import atan
    import acos
    import asin
    import tan
    import cos
    import sin
    import exp
    import log10
    import log
    import pow
    import fgets
    import __libm_sse2_log
    import strtoul
    import putchar
    import fwrite
    import fread
    import fopen
    import ferror
    import feof
    import fclose
    import fputs
    import fputc
    import fflush
    import strerror
    import __DestructExceptionObject
    import exit
    import _endthread
    import _beginthread
    import strchr
    import _wcsicmp
    import wcsrchr
    import realloc
    import tolower
    import sscanf
    import sprintf
    import malloc
    import free
    import __libm_sse2_logf
    import __libm_sse2_tan
    import _stricmp
    import strncpy
    import strstr
    import strncmp
    import __libm_sse2_expf
    import __libm_sse2_atanf
    import memchr
    import __libm_sse2_asinf
    import atof
    import ceil
    import _ftol2_sse
    import __libm_sse2_sin
    import atoi
    import _CIfmod
    import __libm_sse2_powf
    import memset
    import memmove
    import memcpy
    import __libm_sse2_sinf
    import __libm_sse2_cosf
end_table

begin_table ntdll
    import NtProtectVirtualMemory
    import NtFreeVirtualMemory
    import NtDelayExecution
    import NtQueryInformationProcess
    import NtQueryVirtualMemory
    import NtAllocateVirtualMemory
    import NtTerminateProcess
end_table

// The linker ordered the hint/name records independently of their lookup slots.
hint _purecall, 796
hint __libm_sse2_cosf, 181
hint __libm_sse2_sinf, 191
hint memcpy, 1291
hint memmove, 1293
hint memset, 1295
hint __libm_sse2_powf, 189
hint _CIfmod, 65
hint atoi, 1185
hint __libm_sse2_sin, 190
hint _ftol2_sse, 425
hint ceil, 1191
hint atof, 1184
hint __libm_sse2_asinf, 176
hint memchr, 1289
hint __libm_sse2_atanf, 179
hint __libm_sse2_expf, 183
hint strncmp, 1344
hint strstr, 1351
hint strncpy, 1345
hint _stricmp, 894
hint __libm_sse2_tan, 192
hint __libm_sse2_logf, 187
hint free, 1223
hint malloc, 1279
hint sprintf, 1324
hint sscanf, 1328
hint tolower, 1370
hint wcsrchr, 1409
hint _wcsicmp, 1039
hint strchr, 1332
hint _beginthread, 288
hint _endthread, 357
hint exit, 1200
hint __DestructExceptionObject, 128
hint strerror, 1338
hint fflush, 1206
hint fputc, 1218
hint fputs, 1219
hint fclose, 1203
hint feof, 1204
hint ferror, 1205
hint fopen, 1214
hint fread, 1222
hint fwrite, 1234
hint putchar, 1303
hint strtoul, 1356
hint __libm_sse2_log, 184
hint fgets, 1209
hint pow, 1299
hint log, 1276
hint log10, 1277
hint exp, 1201
hint sin, 1322
hint cos, 1195
hint tan, 1363
hint asin, 1180
hint acos, 1177
hint atan, 1181
hint sinh, 1323
hint cosh, 1196
hint tanh, 1364
hint atan2, 1182
hint fmod, 1213
hint ldexp, 1272
hint _ftol2, 424
hint __p__fmode, 208
hint __libm_sse2_pow, 188
hint strlen, 1341
hint strrchr, 1349
hint qsort, 1307
hint strtol, 1355
hint __libm_sse2_acosf, 174
hint __libm_sse2_tanf, 193
hint _vsnprintf_s, 1004
module_name msvcrt
hint Sleep, 1444
hint GetCurrentProcessId, 557
hint GetTickCount64, 806
hint GetLastError, 631
hint SetLastError, 1365
hint RtlUnwind, 1269
hint GetProcAddress, 710
hint EnterCriticalSection, 325
hint LeaveCriticalSection, 989
hint DeleteCriticalSection, 290
hint WaitForSingleObject, 1535
hint GetModuleHandleExA, 653
hint FormatMessageA, 442
hint ReadFile, 1172
hint CloseHandle, 148
module_name KERNEL32
hint CallWindowProcW, 33
hint GetForegroundWindow, 344
hint GetCursorPos, 320
hint ScreenToClient, 776
hint GetWindowLongW, 487
hint SetWindowLongW, 888
hint GetRawInputData, 436
module_name USER32
hint AddFontMemResourceEx, 2
hint RemoveFontMemResourceEx, 819
hint CreateCompatibleDC, 49
hint CreateFontA, 63
hint DeleteDC, 396
hint DeleteObject, 399
hint GetGlyphOutlineW, 676
hint GetTextExtentPoint32W, 735
hint GetFontUnicodeRanges, 671
hint SelectObject, 884
hint SetBkColor, 891
hint SetMapMode, 913
hint SetTextColor, 931
hint SetTextAlign, 929
hint CreateDIBSection, 55
hint ExtTextOutW, 482
module_name GDI32
hint ShellExecuteW, 432
module_name SHELL32
hint NtQueryInformationProcess, 398
hint NtAllocateVirtualMemory, 181
hint NtFreeVirtualMemory, 294
hint NtProtectVirtualMemory, 379
hint NtQueryVirtualMemory, 431
module_name ntdll
hint realloc, 1312
hint QueryPerformanceCounter, 1133
hint QueryPerformanceFrequency, 1134
hint RtlCaptureContext, 1264
hint AddVectoredExceptionHandler, 20
hint RemoveVectoredExceptionHandler, 1249
hint IsBadReadPtr, 916
hint GlobalAlloc, 843
hint GlobalUnlock, 861
hint GlobalLock, 854
hint GlobalFree, 850
hint CreateDirectoryW, 201
hint CreateFileW, 218
hint DeleteFileW, 295
hint FindClose, 393
hint FindFirstFileW, 404
hint FindNextFileW, 416
hint GetFileSize, 608
hint WriteFile, 1594
hint MoveFileW, 1035
hint MessageBoxA, 640
hint IsIconic, 563
hint GetWindowTextW, 501
hint GetClientRect, 305
hint EnumWindows, 266
hint GetClassNameW, 303
hint GetWindowThreadProcessId, 502
hint OpenClipboard, 664
hint CloseClipboard, 79
hint SetClipboardData, 802
hint GetClipboardData, 308
hint EmptyClipboard, 232
hint IsClipboardFormatAvailable, 556
hint NtTerminateProcess, 534
hint NtDelayExecution, 261
