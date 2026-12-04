#pragma once
#include <cstdint>
#include <cstddef>

namespace aw::csgo::sdk {
enum class SendPropType { Int, Float, Vector, VectorXY, String, Array, DataTable, Int64 };

class Variant {
public:
    Variant();
    Variant(SendPropType type, void* data);
    bool operator!=(const Variant& other);

    alignas(8) uint32_t words[4];
    SendPropType type;
};

class RecvTable;
class RecvProxyData;
using RecvVarProxyFn = void (__cdecl *)(RecvProxyData*, void*, void*);
class RecvProp {
public:
    SendPropType GetType();
    const char* name;
    SendPropType type;
    std::byte fields8[24];
    RecvVarProxyFn proxy;
    std::byte fields36[4];
    RecvTable* dataTable;
    int offset;
    std::byte fields48[12];
};
class RecvTable {
public:
    RecvProp* props;
    int count;
    void* decoder;
    const char* name;
};
class ClientNetworkable;
class ClientClass {
public:
    ClientNetworkable* (__cdecl *create)(int entityIndex, int serial);
    void* createEvent;
    const char* name;
    RecvTable* table;
    ClientClass* next;
    int classID;
};
#if INTPTR_MAX == INT32_MAX
static_assert(sizeof(RecvProp) == 60 && offsetof(RecvProp, offset) == 44);
#endif
static_assert(sizeof(Variant) == 24);
} // namespace aw::csgo::sdk
