#pragma once

namespace aw::csgo::sdk {
class GlobalVars {
public:
    static unsigned int s_clientGlobalVars;
    static unsigned int s_serverGlobalVars;
    static unsigned int __init_s_clientGlobalVars();
    static unsigned int __init_s_serverGlobalVars();
    static GlobalVars& Client() { return *reinterpret_cast<GlobalVars*>(s_clientGlobalVars); }

    float realtime;
    int framecount;
    float absoluteframetime, absoluteframestarttimestddev;
    float curtime, frametime;
    int maxClients, tickcount;
    float interval_per_tick;
    int fields36[5];
    int timestampNetworkingBase, timestampRandomizeWindow;
};

class SetGlobalTime {
public:
    SetGlobalTime(float curtime, float frametime);
    ~SetGlobalTime();
private:
    float savedCurtime, savedFrametime;
};
} // namespace aw::csgo::sdk
