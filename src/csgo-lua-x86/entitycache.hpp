#pragma once
#include "../csgo-sdk-x86/clientclass.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace aw::csgo::lua {
class EntityCache {
    using ClassList = std::vector<sdk::ClientClass*>;
    using PropMap = std::unordered_map<std::string, sdk::RecvProp*>;
public:
    EntityCache();
    void CacheClass(sdk::ClientClass* cls);
    bool IsClass(sdk::ClientClass* cls, const std::string& name);
    sdk::RecvProp* FindProp(sdk::ClientClass* cls, const std::string& name);
    int GetPropOffset(const std::string& path);
    int FindPropOffset(const std::string& path);
    void RecursiveCacheClass(ClassList* bases, sdk::RecvTable* table);
    void RecursiveCacheProp(PropMap* props, sdk::RecvTable* table, const std::string& name);
    int RecursiveFindProp(sdk::RecvTable* table, const std::string& path, std::string prefix);
private:
    std::unordered_map<std::string, sdk::ClientClass*> classes;
    std::unordered_map<sdk::ClientClass*, ClassList> hierarchy;
    std::unordered_map<sdk::ClientClass*, PropMap> properties;
    std::unordered_map<std::string, int> offsets;
};
EntityCache& GetEntityCache();
}
