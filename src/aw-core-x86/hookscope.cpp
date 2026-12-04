#include <atomic>

namespace aw {
class HookScope {
    static std::atomic<int> s_activeCalls;
};

// hookscope.obj contributes this zero-filled word at RVA 0x295f1c.
std::atomic<int> HookScope::s_activeCalls{0};
}
