#include "entitycache.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../csgo-sdk-x86/classhelper.hpp"
#include <algorithm>
#include <utility>

namespace aw::csgo::lua {
using sdk::ClientClass;
using sdk::RecvProp;
using sdk::RecvTable;
namespace {
constexpr unsigned baseclassHash = 0x260da774;

ClientClass* allClasses() {
    auto* client = sdk::HLClient::Get();
    return client->vtable->getAllClasses(client);
}
}

EntityCache::EntityCache() = default;
EntityCache& GetEntityCache() {
    static EntityCache cache;
    return cache;
}

void EntityCache::CacheClass(ClientClass* cls) {
    auto& bases = hierarchy[cls];
    bases.push_back(cls);
    classes.emplace(std::make_pair(cls->name, cls));
    RecursiveCacheClass(&bases, cls->table);
}

void EntityCache::RecursiveCacheClass(ClassList* bases, RecvTable* table) {
    for (int i = 0; i < table->count; ++i) {
        const auto& prop = table->props[i];
        if (Crc32Str(prop.name) != baseclassHash || !prop.dataTable) continue;
        if (auto* base = sdk::GetClientClass(prop.dataTable)) {
            classes.emplace(std::make_pair(base->name, base));
            bases->push_back(base);
        }
        RecursiveCacheClass(bases, prop.dataTable);
    }
}

bool EntityCache::IsClass(ClientClass* cls, const std::string& name) {
    if (hierarchy.find(cls) == hierarchy.end()) CacheClass(cls);
    const auto entry = hierarchy.find(cls);
    if (entry == hierarchy.end()) return false;
    const auto& bases = entry->second;
    ClientClass* target = nullptr;
    if (auto it = classes.find(name); it != classes.end()) {
        target = it->second;
    } else {
        for (target = allClasses(); target; target = target->next) {
            if (name == target->name) {
                CacheClass(target);
                break;
            }
        }
    }
    return std::find(bases.begin(), bases.end(), target) != bases.end();
}

void EntityCache::RecursiveCacheProp(PropMap* props, RecvTable* table, const std::string& name) {
    for (int i = 0; i < table->count; ++i) {
        auto& prop = table->props[i];
        if (Crc32Str(prop.name) == baseclassHash) {
            if (prop.dataTable) RecursiveCacheProp(props, prop.dataTable, name);
        } else if (name == prop.name) {
            props->emplace(std::make_pair(prop.name, &prop));
            return;
        }
    }
}

RecvProp* EntityCache::FindProp(ClientClass* cls, const std::string& name) {
    auto entry = properties.find(cls);
    if (entry == properties.end()) {
        RecursiveCacheProp(&properties[cls], cls->table, name);
        entry = properties.find(cls);
        if (entry == properties.end()) return nullptr;
    }
    auto& props = entry->second;
    auto it = props.find(name);
    if (it == props.end()) {
        RecursiveCacheProp(&props, cls->table, name);
        it = props.find(name);
    }
    return it == props.end() ? nullptr : it->second;
}

int EntityCache::RecursiveFindProp(RecvTable* table, const std::string& path, std::string prefix) {
    for (int i = 0; i < table->count; ++i) {
        const auto& prop = table->props[i];
        if (Crc32Str(prop.name) == baseclassHash) {
            if (prop.dataTable) {
                int offset = RecursiveFindProp(prop.dataTable, path, prefix);
                if (offset != -1) return offset;
            }
            continue;
        }
        const char* name = prop.name;
        while (*name == '0') ++name;
        auto childPath = prefix + '>' + name;
        if (childPath == path) return prop.offset;
        if (prop.dataTable) {
            int offset = RecursiveFindProp(prop.dataTable, path, childPath);
            if (offset != -1) return prop.offset + offset;
        }
    }
    return -1;
}

int EntityCache::FindPropOffset(const std::string& path) {
    auto separator = path.find('>');
    if (separator == std::string::npos) return -1;
    auto root = path.substr(0, separator);
    for (auto* cls = allClasses(); cls; cls = cls->next) {
        if (root == cls->table->name) return RecursiveFindProp(cls->table, path, root);
    }
    return -1;
}

int EntityCache::GetPropOffset(const std::string& path) {
    if (auto it = offsets.find(path); it != offsets.end()) return it->second;
    int offset = FindPropOffset(path);
    if (offset != -1) offsets[path] = offset;
    return offset;
}
}
