#include "recvproxy.hpp"

namespace aw::csgo::sdk {
void RecvProxy::Hook(RecvProp* property, RecvVarProxyFn callback) {
    prop = property;
    original = property->proxy;
    property->proxy = callback;
}

void RecvProxy::OrgProxyFn(RecvProxyData* data, void* owner, void* output) {
    if (original) original(data, owner, output);
}

void RecvProxy::Unhook() {
    if (prop) prop->proxy = original;
}
}
