#pragma once

namespace aw::hk {

class VTable {
public:
    void Hook(void* instance);
    void HookMethod(int index, void* hookFn, void** outOriginal);
    void** GetTable() const { return m_copy; }
    void** GetOriginalTable() const { return m_original; }
    void* GetInstance() const { return m_instance; }
    void Unhook(bool destroyOnly = false);

private:
    void*** m_instance = nullptr;
    void** m_original = nullptr;
    void** m_copy = nullptr;
};

} // namespace aw::hk
