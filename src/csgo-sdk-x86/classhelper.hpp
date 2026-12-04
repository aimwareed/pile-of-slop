#pragma once
#include "clientclass.hpp"
#include <string>

namespace aw::csgo::sdk {
class bf_write;
struct datamap_t;
struct typedescription_t {
    int type;
    const char* name;
    int field8;
    unsigned short elementCount, flags;
    std::byte fields16[12];
    datamap_t* embedded;
    int byteSize;
    std::byte fields36[12];
    int offset, packedOffset, field56;
};
struct datacopyrun_t {
    int firstField, lastField, offset, packedOffset, byteSize;
};
struct datamapinfo_t {
    typedescription_t* fields;
    int fieldAllocation, fieldGrowSize, fieldCount;
    typedescription_t* fieldElements;
    int packedStart, packedSize;
    datacopyrun_t* runs;
    int runAllocation, runGrowSize, runCount;
    datacopyrun_t* runElements;
};
struct datamap_t {
    typedescription_t* fields;
    int count;
    const char* name;
    datamap_t* baseMap;
    int packedSize;
    datamapinfo_t* optimized; // Two groups, local and networked.
};
class SendTable;
class SendTablePrecalc;
class SendProp {
public:
    std::byte fields0[8];
    SendPropType type;
    std::byte fields12[36];
    const char* name;
    std::byte fields52[12];
    void (__cdecl *proxy)(const SendProp*, const void* object, const void* data, Variant* value, int element, int objectId);
    void* tableProxy;
    SendTable* dataTable;
    std::byte fields76[8];
};
class SendTable {
public:
    SendProp* props;
    int count;
    const char* name;
    SendTablePrecalc* precalc;
};
class SendTablePrecalc {
public:
    std::byte fields0[44];
    SendProp** flatProps;
    std::byte fields48[8];
    int flatCount;
};
struct ServerClass {
    const char* name;
    SendTable* table;
    ServerClass* next;
};
class HLClient {
public:
    struct VTable {
        void* slots0to23[24];
        bool (__thiscall *writeUsercmdDeltaToBuffer)(HLClient*, int, bf_write*, int, int, bool);
        void* slots25to31[7];
        ClientClass* (__thiscall *getAllClasses)(HLClient*);
    };
    const VTable* vtable;
    static HLClient* GetDynamic();
    static HLClient* Get();
    static HLClient* s_ptr;
};
class ServerGameDLL {
public:
    struct VTable {
        void* slots0to9[10];
        ServerClass* (__thiscall *getAllServerClasses)(ServerGameDLL*);
    };
    const VTable* vtable;
    static ServerGameDLL* s_ptr;
    static ServerGameDLL* Get();
    static ServerGameDLL* GetDynamic();
};

int FindDataMapOffsetR(datamap_t* map, unsigned int hash);
int GetDataMapOffset(datamap_t* map, unsigned int hash);
int FindRecvPropOffsetR(RecvTable* table, unsigned int hash, std::string prefix);
int GetRecvPropOffset(RecvTable* table, unsigned int hash);
RecvTable* FindRecvTableR(RecvTable* table, unsigned int hash, std::string path);
RecvTable* GetRecvTableInternal(unsigned int hash);
ClientClass* GetClientClass(unsigned int hash);
ClientClass* GetClientClass(RecvTable* table);
RecvProp* GetRecvProp(RecvTable* table, unsigned int hash);
RecvTable* GetRecvTable(unsigned int hash);
RecvTable* GetRecvTable(RecvTable* parent, unsigned int hash);
SendProp* GetSendProp(SendTable* table, unsigned int hash);
SendProp* GetSendPropFromOffset(SendTable* send, RecvTable* recv, int offset, SendTablePrecalc* precalc, int base);
SendTable* GetSendTable(unsigned int hash);
SendTable* GetSendTable(SendTable* parent, unsigned int hash);
#if INTPTR_MAX == INT32_MAX
static_assert(sizeof(datamapinfo_t) == 48 && offsetof(datamap_t, optimized) == 20);
static_assert(sizeof(typedescription_t) == 60 && sizeof(SendProp) == 84);
#endif
}
