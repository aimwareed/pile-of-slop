#pragma once

namespace aw::csgo::sdk {
class ServerEntity {
public:
    static void Init();
};
ServerEntity* GetServerEntity(int index);
}
