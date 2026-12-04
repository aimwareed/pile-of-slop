#pragma once
#include "classhelper.hpp"
#include "bitbuf.hpp"
#include "../aw-core-x86/eulerangles.hpp"

namespace aw::csgo::sdk {
struct DecodeInfo {
    RecvProp* recvProp;
    Variant value;
    int element, objectId;
    void* structure;
    void* destination;
    SendProp* sendProp;
    bf_read* reader;
    char stringBuffer[512];
};
struct PropTypeFns {
    void (__cdecl *encode)(const void* object, const Variant* value, const SendProp* prop, bf_write* writer, int objectId);
    void (__cdecl *decode)(DecodeInfo* info);
    void* remainingSlots[7];
};
extern PropTypeFns* g_PropTypeFns;
Variant NetVarCompress(SendProp* prop, Variant value);
float NetVarCompressFloat(SendProp* prop, float value);
int NetVarCompressInt(SendProp* prop, int value);
EulerAngles NetVarCompressEyeAngles(const EulerAngles& angles);
#if INTPTR_MAX == INT32_MAX
static_assert(offsetof(DecodeInfo, reader) == 52 && sizeof(DecodeInfo) == 568);
#endif
}
