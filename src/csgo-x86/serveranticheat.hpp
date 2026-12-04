#pragma once
#include <string>
#include <unordered_map>
#include <vector>

namespace aw::csgo::mod::impl {
struct ServerAntiCheat {
    ~ServerAntiCheat();
    ServerAntiCheat& operator=(ServerAntiCheat&& other);

    std::unordered_map<std::string, std::string> replicatedVars;
    std::vector<std::string> eventNames;
    std::vector<unsigned int> eventNameHashes;
    unsigned char valveDedicated{};
};
}
