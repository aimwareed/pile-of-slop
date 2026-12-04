#pragma once
#include "../csgo-sdk-x86/classhelper.hpp"
#include <vector>

namespace aw::csgo::sdk { class BaseEntity; }
namespace aw::csgo::mod {
struct PredictionSendPropEntry {
    sdk::SendProp* prop;
    int offset;
};
struct PredictionSendPropFields {
    std::vector<PredictionSendPropEntry> entries;
};
struct PredictionSendPropMap {
    std::vector<PredictionSendPropFields> fields;
};
class PredictionCopy {
public:
    PredictionCopy() = default;
    PredictionCopy(const PredictionCopy&) = default;
    PredictionCopy(PredictionCopy&&) = default;
    PredictionCopy& operator=(const PredictionCopy&) = default;
    PredictionCopy& operator=(PredictionCopy&& other) noexcept;

    enum TransferMode { Save = 0, Restore = 1, CompareNetworked = 2 };
    bool TransferData(sdk::BaseEntity* entity, int mode);
    std::size_t Size() const { return buffer.size(); }
private:
    static PredictionSendPropMap& GetNetworkedDataMapProps(sdk::BaseEntity*, sdk::datamapinfo_t*);
    static bool TransferDataMapCopy(sdk::BaseEntity*, std::vector<unsigned char>*, sdk::datamap_t*, TransferMode);
    template<int PackedDestination>
    static bool TransferDataMapFields(sdk::BaseEntity*, unsigned char*, sdk::datamapinfo_t*);
    static bool TransferFieldForProp(void* destination, void* source, int size, const char* name, sdk::SendProp*);
    std::vector<unsigned char> buffer;
};
}
