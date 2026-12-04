#include "predictioncopy.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/netvarcompress.hpp"
#include <algorithm>
#include <cstring>
#include <unordered_map>
#include <utility>

namespace aw::csgo::mod {
PredictionCopy& PredictionCopy::operator=(PredictionCopy&& other) noexcept {
    if (this != &other) buffer = std::move(other.buffer);
    return *this;
}

PredictionSendPropMap& PredictionCopy::GetNetworkedDataMapProps(sdk::BaseEntity* entity, sdk::datamapinfo_t* group) {
    static std::unordered_map<unsigned int, PredictionSendPropMap> networkedMapProps;
    auto& networkable = entity->networkable;
    auto* recv = networkable.vtable->getClientClass(&networkable)->table;
    const auto hash = Crc32Str(recv->name);
    auto found = networkedMapProps.find(hash);
    if (found != networkedMapProps.end()) return found->second;
    auto& mapping = networkedMapProps[hash];

    mapping.fields.resize(group->fieldCount);
    if (auto* send = sdk::GetSendTable(hash)) {
        for (int i = 0; i < group->fieldCount; ++i) {
            const auto& field = group->fields[i];
            auto& entries = mapping.fields[i].entries;
            for (int offset = field.offset; offset < field.offset + field.byteSize; offset += 4) {
                if (auto* prop = sdk::GetSendPropFromOffset(send, recv, offset, send->precalc, 0)) {
                    const PredictionSendPropEntry entry{prop, offset};
                    entries.push_back(entry);
                }
            }
        }
    }
    return mapping;
}

bool PredictionCopy::TransferFieldForProp(void* destination, void* source, int size, const char*, sdk::SendProp* prop) {
    using sdk::SendPropType;
    if (prop->type != SendPropType::Float && prop->type != SendPropType::Vector && prop->type != SendPropType::VectorXY)
        return false;

    sdk::Variant dst(prop->type, destination), src(prop->type, source);
    auto packedDst = sdk::NetVarCompress(prop, dst);
    auto packedSrc = sdk::NetVarCompress(prop, src);
    if (packedDst != packedSrc && packedDst != src && dst != src) {
        std::memcpy(destination, source, size);
        return true;
    }
    std::memcpy(source, destination, size);
    return false;
}

template<int PackedDestination>
bool PredictionCopy::TransferDataMapFields(sdk::BaseEntity* entity, unsigned char* packed, sdk::datamapinfo_t* group) {
    auto& mapping = GetNetworkedDataMapProps(entity, group);
    bool changed = false;
    for (int i = 0; i < group->fieldCount; ++i) {
        const auto& field = group->fields[i];
        auto* live = reinterpret_cast<unsigned char*>(entity) + field.offset;
        auto* dst = live;
        auto* src = packed + field.packedOffset;
        if constexpr (PackedDestination) std::swap(src, dst);
        const int stride = field.byteSize / field.elementCount;
        const auto& entries = mapping.fields[i].entries;
        if (entries.empty()) {
            if (std::memcmp(dst, src, field.byteSize) != 0) {
                std::memcpy(dst, src, field.byteSize);
                changed = true;
            }
        } else if (entries.size() == 1) {
            auto* prop = entries.front().prop;
            if (prop->dataTable) prop = prop->dataTable->props;
            for (int j = 0; j < field.elementCount; ++j) {
                changed |= TransferFieldForProp(dst, src, stride, field.name, prop);
                src += stride;
                dst += stride;
            }
        } else {
            for (std::size_t j = 0; j < entries.size(); ++j) {
                const int end = j + 1 < entries.size() ? entries[j + 1].offset : field.offset + field.byteSize;
                const int size = end - entries[j].offset;
                changed |= TransferFieldForProp(dst, src, size, field.name, entries[j].prop);
                dst += size;
                src += size;
            }
        }
    }
    return changed;
}

template bool PredictionCopy::TransferDataMapFields<0>(sdk::BaseEntity*, unsigned char*, sdk::datamapinfo_t*);
template bool PredictionCopy::TransferDataMapFields<1>(sdk::BaseEntity*, unsigned char*, sdk::datamapinfo_t*);

bool PredictionCopy::TransferDataMapCopy(sdk::BaseEntity* entity, std::vector<unsigned char>* packed,
                                         sdk::datamap_t* map, TransferMode mode) {
    auto* groups = map->optimized;
    packed->resize(std::max(groups[0].packedStart + groups[0].packedSize,
                            groups[1].packedStart + groups[1].packedSize));
    if (mode & CompareNetworked) {
        if (mode & Restore) return TransferDataMapFields<1>(entity, packed->data(), groups + 1);
        return TransferDataMapFields<0>(entity, packed->data(), groups + 1);
    }
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < groups[i].runCount; ++j) {
            const auto& run = groups[i].runs[j];
            auto* live = reinterpret_cast<unsigned char*>(entity) + run.offset;
            auto* saved = packed->data() + run.packedOffset;
            if (mode & Restore) std::memcpy(live, saved, run.byteSize);
            else std::memcpy(saved, live, run.byteSize);
        }
    }
    return false;
}

bool PredictionCopy::TransferData(sdk::BaseEntity* entity, int mode) {
    auto* map = entity->vtable->getPredDescMap(entity);
    return map && TransferDataMapCopy(entity, &buffer, map, static_cast<TransferMode>(mode));
}
}
