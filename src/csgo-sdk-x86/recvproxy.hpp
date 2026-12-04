#pragma once
#include "clientclass.hpp"

namespace aw::csgo::sdk {
class RecvProxy {
public:
    void Hook(RecvProp* property, RecvVarProxyFn callback);
    void OrgProxyFn(RecvProxyData* data, void* owner, void* output);
    void Unhook();
protected:
    RecvProp* prop = nullptr;
    RecvVarProxyFn original = nullptr;
};
}
