#pragma once
#include <cstddef>

namespace aw::csgo::sdk {
class BasePlayer;
class UserCmd;
struct MovementData;
class MoveHelper {
public:
    struct VTable {
        void* slot0;
        void (__thiscall *setHost)(MoveHelper*, BasePlayer*);
    };
    const VTable* vtable;
};
struct PredictionSystem {
    void* vtable;
    PredictionSystem* next;
    bool suppressEvents;
};
MoveHelper* GetMoveHelper();
PredictionSystem* GetPredictionSystems();

class Prediction {
public:
    struct VTable {
        void* slots0to2[3];
        void (__thiscall *update)(Prediction*, int, bool, int, int);
        void* slots4to18[15];
        void (__thiscall *runCommand)(Prediction*, BasePlayer*, UserCmd*, MoveHelper*);
        void (__thiscall *setupMove)(Prediction*, BasePlayer*, UserCmd*, MoveHelper*, MovementData*);
        void (__thiscall *finishMove)(Prediction*, BasePlayer*, UserCmd*, MovementData*);
    };
    const VTable* vtable;
    std::byte fields4[4];
    bool inPrediction;
    std::byte fields9[15];
    bool firstTimePredicted;
    int commandsPredicted;
    static Prediction* s_ptr;
    static Prediction* Get(), *GetDynamic();
    void RestoreOriginalEntityState(int slot);
    void RestoreEntityToPredictedFrame(int slot, int frame);
};
}
