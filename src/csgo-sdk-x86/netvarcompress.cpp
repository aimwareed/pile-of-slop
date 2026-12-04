#include "netvarcompress.hpp"
#include <bit>

namespace aw::csgo::sdk {
Variant NetVarCompress(SendProp* prop, Variant value) {
    alignas(4) unsigned char data[256];
    bf_write writer;
    writer.StartWriting(data, sizeof(data));
    g_PropTypeFns[static_cast<int>(prop->type)].encode(nullptr, &value, prop, &writer, -1);

    bf_read reader;
    reader.StartReading(data, writer.GetNumBytesWritten());
    DecodeInfo info;
    info.recvProp = nullptr;
    info.value.type = prop->type;
    info.objectId = -1;
    info.structure = nullptr;
    info.destination = nullptr;
    info.sendProp = prop;
    info.reader = &reader;
    g_PropTypeFns[static_cast<int>(prop->type)].decode(&info);
    return info.value;
}
float NetVarCompressFloat(SendProp* prop, float value) {
    return std::bit_cast<float>(NetVarCompress(prop, Variant(SendPropType::Float, &value)).words[0]);
}
int NetVarCompressInt(SendProp* prop, int value) {
    return std::bit_cast<int>(NetVarCompress(prop, Variant(SendPropType::Int, &value)).words[0]);
}
EulerAngles NetVarCompressEyeAngles(const EulerAngles& angles) {
    static SendProp* pitchProp;
    static SendProp* yawProp;
    if (!pitchProp) {
        auto* table = GetSendTable(0x8b5a9bc0);
        pitchProp = GetSendProp(table, 0x84e764da);
        yawProp = GetSendProp(table, 0x9dfc559b);
    }
    Variant pitch, yaw;
    pitch.type = pitchProp->type;
    yaw.type = yawProp->type;
    pitchProp->proxy(pitchProp, nullptr, &angles.pitch, &pitch, 0, 0);
    yawProp->proxy(yawProp, nullptr, &angles.yaw, &yaw, 0, 0);
    return {std::bit_cast<float>(NetVarCompress(pitchProp, pitch).words[0]),
            std::bit_cast<float>(NetVarCompress(yawProp, yaw).words[0]), 0.0f};
}
}
