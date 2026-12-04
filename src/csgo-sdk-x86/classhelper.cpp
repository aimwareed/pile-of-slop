#include "classhelper.hpp"
#include "interface.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/errorhandler.hpp"
#include <cstring>
#include <span>

namespace aw::csgo::sdk {
namespace {
constexpr unsigned int baseclassHash = 0x260da774;

ClientClass* clientClasses() {
    auto* client = HLClient::GetDynamic();
    return client->vtable->getAllClasses(client);
}
template<class Table> auto properties(Table* table) {
    return std::span(table->props, static_cast<std::size_t>(table->count));
}
}

HLClient* HLClient::GetDynamic() {
    return static_cast<HLClient*>(GetModuleInterface(0xc9f4e76b, 0xac43a333));
}
HLClient* HLClient::s_ptr = GetDynamic();
HLClient* HLClient::Get() { return s_ptr; }
ServerGameDLL* ServerGameDLL::s_ptr = GetDynamic();
ServerGameDLL* ServerGameDLL::Get() { return s_ptr; }
ServerGameDLL* ServerGameDLL::GetDynamic() {
    return static_cast<ServerGameDLL*>(GetModuleInterface(0xd0997e95, 0xd53641a5));
}

int FindDataMapOffsetR(datamap_t* map, unsigned int hash) {
    for (; map; map = map->baseMap) {
        for (int i = 0; i < map->count; ++i) {
            auto& field = map->fields[i];
            if (field.type == 10) {
                const int offset = FindDataMapOffsetR(field.embedded, hash);
                if (offset != -1) return offset;
            } else if (field.name && Crc32Str(field.name) == hash) {
                return field.offset;
            }
        }
    }
    return -1;
}
int GetDataMapOffset(datamap_t* map, unsigned int hash) {
    const int offset = FindDataMapOffsetR(map, hash);
    if (offset != -1) return offset;
    ErrorHandler("Generic");
    return 0;
}

int FindRecvPropOffsetR(RecvTable* table, unsigned int hash, std::string prefix) {
    for (auto& prop : properties(table)) {
        if (Crc32Str(prop.name) == baseclassHash) continue;
        const std::string path = prefix + prop.name;
        if (Crc32(path.data(), path.size()) == hash) return prop.offset;
        if (prop.dataTable) {
            const int child = FindRecvPropOffsetR(prop.dataTable, hash, path + ".");
            if (child != -1) return prop.offset + child;
        }
    }
    return -1;
}
int GetRecvPropOffset(RecvTable* table, unsigned int hash) {
    const int offset = FindRecvPropOffsetR(table, hash, "");
    if (offset != -1) return offset;
    ErrorHandler("Generic");
    return 0;
}
RecvProp* GetRecvProp(RecvTable* table, unsigned int hash) {
    for (auto& prop : properties(table))
        if (Crc32Str(prop.name) == hash) return &prop;
    ErrorHandler("Generic");
    return nullptr;
}
RecvTable* FindRecvTableR(RecvTable* table, unsigned int hash, std::string path) {
    for (auto& prop : properties(table)) {
        if (Crc32Str(prop.name) == baseclassHash || !prop.dataTable) continue;
        const std::string childPath = path + "." + prop.dataTable->name;
        if (Crc32(childPath.data(), childPath.size()) == hash) return prop.dataTable;
        if (auto* nested = FindRecvTableR(prop.dataTable, hash, childPath)) return nested;
    }
    return nullptr;
}
RecvTable* GetRecvTableInternal(unsigned int hash) {
    for (auto* cls = clientClasses(); cls; cls = cls->next) {
        if (Crc32Str(cls->table->name) == hash) return cls->table;
        if (auto* table = FindRecvTableR(cls->table, hash, cls->table->name)) return table;
    }
    ErrorHandler("Generic");
    return nullptr;
}
RecvTable* GetRecvTable(unsigned int hash) {
    for (auto* cls = clientClasses(); cls; cls = cls->next)
        if (Crc32Str(cls->table->name) == hash) return cls->table;
    ErrorHandler("Generic");
    return nullptr;
}
RecvTable* GetRecvTable(RecvTable* parent, unsigned int hash) {
    for (auto& prop : properties(parent))
        if (Crc32Str(prop.name) != baseclassHash && prop.dataTable && Crc32Str(prop.dataTable->name) == hash)
            return prop.dataTable;
    ErrorHandler("Generic");
    return nullptr;
}
ClientClass* GetClientClass(unsigned int hash) {
    for (auto* cls = clientClasses(); cls; cls = cls->next)
        if (Crc32Str(cls->name) == hash) return cls;
    ErrorHandler("Generic");
    return nullptr;
}
ClientClass* GetClientClass(RecvTable* table) {
    for (auto* cls = clientClasses(); cls; cls = cls->next)
        if (cls->table == table) return cls;
    return nullptr;
}

SendProp* GetSendProp(SendTable* table, unsigned int hash) {
    for (int i = 0; i < table->count; ++i)
        if (Crc32Str(table->props[i].name) == hash) return &table->props[i];
    ErrorHandler("Generic");
    return nullptr;
}
SendTable* GetSendTable(unsigned int hash) {
    auto* server = ServerGameDLL::Get();
    for (auto* cls = server->vtable->getAllServerClasses(server); cls; cls = cls->next)
        if (Crc32Str(cls->table->name) == hash) return cls->table;
    ErrorHandler("Generic");
    return nullptr;
}
SendTable* GetSendTable(SendTable* parent, unsigned int hash) {
    for (int i = 0; i < parent->count; ++i) {
        auto& prop = parent->props[i];
        if (Crc32Str(prop.name) != baseclassHash && prop.dataTable && Crc32Str(prop.dataTable->name) == hash)
            return prop.dataTable;
    }
    ErrorHandler("Generic");
    return nullptr;
}
SendProp* GetSendPropFromOffset(SendTable* send, RecvTable* recv, int offset, SendTablePrecalc* precalc, int base) {
    for (auto& out : properties(send)) {
        for (auto& in : properties(recv)) {
            if (std::strcmp(in.name, out.name) != 0) continue;
            const int position = base + in.offset;
            if (position == offset) {
                if (!precalc) return &out;
                for (int i = 0; i < precalc->flatCount; ++i)
                    if (precalc->flatProps[i] == &out) return &out;
            }
            if (out.dataTable && in.dataTable) {
                if (auto* child = GetSendPropFromOffset(out.dataTable, in.dataTable, offset, precalc, position))
                    return child;
            }
            break;
        }
    }
    return nullptr;
}
} // namespace aw::csgo::sdk
