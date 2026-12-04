#pragma once

#ifdef __cplusplus
// Keep project constructors outside the platform CRT's .CRT$XC range.
#pragma section(".awcrt$XCU", read)
#pragma init_seg(".awcrt$XCU")
#endif
